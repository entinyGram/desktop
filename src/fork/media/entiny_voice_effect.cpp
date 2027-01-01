#include "entiny/media/entiny_voice_effect.h"

#include "ffmpeg/ffmpeg_bytes_io_wrap.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Entiny::Voice {
namespace {

constexpr auto kRate = 48000;

class Filter final {
public:
	explicit Filter(Effect effect) : _effect(effect) {
	}

	float sample(float x) {
		switch (_effect) {
		case Effect::Echo: {
			const auto delayed = _delay[_index];
			_delay[_index] = x;
			_index = (_index + 1) % _delay.size();
			return 0.72f * x + 0.28f * delayed;
		}
		case Effect::Robot:
			return x * (0.25f + 0.75f * oscillator(72));
		case Effect::Radio:
			_low += 0.04f * (x - _low);
			_band += 0.34f * (x - _low - _band);
			return 0.64f * std::tanh(3.f * _band);
		case Effect::Tremolo:
			return x * (0.65f + 0.35f * oscillator(6));
		default:
			return x;
		}
	}

private:
	float oscillator(int frequency) {
		_phase = (_phase + frequency) % kRate;
		return float(std::sin(_phase * (6.283185307179586 / kRate)));
	}

	const Effect _effect;
	std::array<float, kRate / 5> _delay = {};
	int _index = 0;
	int _phase = 0;
	float _low = 0.f;
	float _band = 0.f;
};

} // namespace

QByteArray Render(
		const QByteArray &source,
		Effect effect,
		const std::atomic<bool> &cancelled) {
	using namespace FFmpeg;
	if (cancelled || source.isEmpty()) {
		return {};
	} else if (effect == Effect::Original) {
		return source;
	}
	auto reader = ReadBytesWrap{
		.size = source.size(),
		.data = reinterpret_cast<const uchar*>(source.constData()),
	};
	auto input = MakeFormatPointer(
		&reader, &ReadBytesWrap::Read, nullptr, &ReadBytesWrap::Seek);
	if (!input || avformat_find_stream_info(input.get(), nullptr) < 0
		|| input->nb_streams != 1) {
		return {};
	}
	const auto stream = input->streams[0];
	if (stream->codecpar->codec_id != AV_CODEC_ID_OPUS
		|| stream->codecpar->ch_layout.nb_channels != 1) {
		return {};
	}
	auto decoder = MakeCodecPointer({ .stream = stream });
	auto writer = WriteBytesWrap();
	auto output = MakeWriteFormatPointer(
		&writer, nullptr, &WriteBytesWrap::Write, &WriteBytesWrap::Seek, "opus"_q);
	const auto libopus = avcodec_find_encoder_by_name("libopus");
	const auto codec = libopus ? libopus : avcodec_find_encoder(AV_CODEC_ID_OPUS);
	if (!decoder || !output || !codec) {
		return {};
	}
	auto encoder = CodecPointer(avcodec_alloc_context3(codec));
	if (!encoder) {
		return {};
	}
	encoder->sample_fmt = libopus ? AV_SAMPLE_FMT_FLT : AV_SAMPLE_FMT_FLTP;
	encoder->sample_rate = kRate;
	encoder->ch_layout = AV_CHANNEL_LAYOUT_MONO;
	encoder->time_base = AVRational{ 1, kRate };
	encoder->bit_rate = 32000;
	if (output->oformat->flags & AVFMT_GLOBALHEADER) {
		encoder->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
	}
	if (avcodec_open2(encoder.get(), codec, nullptr) < 0 || encoder->frame_size <= 0) {
		return {};
	}
	const auto track = avformat_new_stream(output.get(), nullptr);
	if (!track || avcodec_parameters_from_context(track->codecpar, encoder.get()) < 0) {
		return {};
	}
	track->time_base = encoder->time_base;
	if (avformat_write_header(output.get(), nullptr) < 0) {
		return {};
	}
	auto frame = MakeFramePointer();
	auto decoded = MakeFramePointer();
	if (!frame || !decoded) {
		return {};
	}
	frame->format = encoder->sample_fmt;
	frame->sample_rate = kRate;
	frame->ch_layout = AV_CHANNEL_LAYOUT_MONO;
	frame->nb_samples = encoder->frame_size;
	if (av_frame_get_buffer(frame.get(), 0) < 0) {
		return {};
	}
	auto encoded = Packet();
	auto &packet = encoded.fields();
	const auto encode = [&](AVFrame *samples) {
		if (avcodec_send_frame(encoder.get(), samples) < 0) {
			return false;
		}
		while (!cancelled) {
			const auto status = avcodec_receive_packet(encoder.get(), &packet);
			if (status < 0) {
				return status == (samples ? AVERROR(EAGAIN) : AVERROR_EOF);
			}
			packet.stream_index = track->index;
			av_packet_rescale_ts(&packet, encoder->time_base, track->time_base);
			if (av_interleaved_write_frame(output.get(), &packet) < 0) {
				return false;
			}
		}
		return false;
	};
	auto filter = Filter(effect);
	auto total = int64_t(0);
	auto filled = 0;
	auto incoming = Packet();
	auto &chunk = incoming.fields();
	while (!cancelled) {
		const auto read = av_read_frame(input.get(), &chunk);
		const auto done = (read == AVERROR_EOF);
		if ((read < 0 && !done)
			|| avcodec_send_packet(decoder.get(), done ? nullptr : &chunk) < 0) {
			return {};
		}
		av_packet_unref(&chunk);
		while (!cancelled) {
			const auto status = avcodec_receive_frame(decoder.get(), decoded.get());
			if (status == (done ? AVERROR_EOF : AVERROR(EAGAIN))) {
				break;
			}
			if (status < 0 || decoded->sample_rate != kRate
				|| decoded->ch_layout.nb_channels != 1) {
				return {};
			}
			const auto format = av_get_packed_sample_fmt(AVSampleFormat(decoded->format));
			if (format != AV_SAMPLE_FMT_FLT && format != AV_SAMPLE_FMT_S16) {
				return {};
			}
			const auto data = decoded->data[0];
			for (auto i = 0; i != decoded->nb_samples; ++i) {
				if (!filled && av_frame_make_writable(frame.get()) < 0) {
					return {};
				}
				const auto x = (format == AV_SAMPLE_FMT_FLT)
					? reinterpret_cast<const float*>(data)[i]
					: reinterpret_cast<const int16_t*>(data)[i] / 32768.f;
				reinterpret_cast<float*>(frame->data[0])[filled++] =
					filter.sample(std::clamp(x, -1.f, 1.f));
				if (filled == encoder->frame_size) {
					frame->pts = total;
					if (!encode(frame.get())) {
						return {};
					}
					total += filled;
					filled = 0;
				}
			}
		}
		if (done) break;
	}
	if (cancelled || (!total && !filled)) {
		return {};
	}
	if (filled) {
		frame->pts = total;
		frame->nb_samples = filled;
		if (!encode(frame.get())) {
			return {};
		}
	}
	if (!encode(nullptr) || av_write_trailer(output.get()) < 0) {
		return {};
	}
	return std::move(writer.content);
}

}
