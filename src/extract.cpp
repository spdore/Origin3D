#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <vector>
#include <iostream>
#include <fstream>
#include <stdexcept>
using namespace std;
using Microsoft::WRL::ComPtr;
#pragma comment(lib, "mfplat")
#pragma comment(lib, "mfreadwrite")
#pragma comment(lib, "mfuuid")
#pragma comment(lib, "ole32")
void ck(HRESULT h)
{
    if (FAILED(h))
    {
        cerr << hex << h << endl;
        throw runtime_error("Media Foundation");
    }
}
void extract(bool video)
{
    ComPtr<IMFSourceReader> r;
    ck(MFCreateSourceReaderFromURL(L"..\\input\\111.mp4", nullptr, &r));
    const DWORD stream = video ? MF_SOURCE_READER_FIRST_VIDEO_STREAM : MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    ck(r->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE));
    ck(r->SetStreamSelection(stream, TRUE));
    ComPtr<IMFMediaType> t;
    ck(r->GetNativeMediaType(stream, 0, &t));
    if (video)
        cout << "native matrix " << MFGetAttributeUINT32(t.Get(), MF_MT_YUV_MATRIX, 0) << " nominal range "
             << MFGetAttributeUINT32(t.Get(), MF_MT_VIDEO_NOMINAL_RANGE, 0) << " primaries "
             << MFGetAttributeUINT32(t.Get(), MF_MT_VIDEO_PRIMARIES, 0) << endl;
    t.Reset();
    ck(MFCreateMediaType(&t));
    ck(t->SetGUID(MF_MT_MAJOR_TYPE, video ? MFMediaType_Video : MFMediaType_Audio));
    ck(t->SetGUID(MF_MT_SUBTYPE, video ? MFVideoFormat_NV12 : MFAudioFormat_PCM));
    ck(r->SetCurrentMediaType(stream, nullptr, t.Get()));
    UINT32 w = 0, h = 0, rate = 0, ch = 0, bits = 0;
    auto format = [&]() {
        t.Reset();
        ck(r->GetCurrentMediaType(stream, &t));
        GUID fmt;
        ck(t->GetGUID(MF_MT_SUBTYPE, &fmt));
        if (fmt != (video ? MFVideoFormat_NV12 : MFAudioFormat_PCM))
            throw runtime_error("type");
        if (video)
        {
            ck(MFGetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, &w, &h));
            cout << w << " x " << h << " matrix " << MFGetAttributeUINT32(t.Get(), MF_MT_YUV_MATRIX, 0)
                 << " range " << MFGetAttributeUINT32(t.Get(), MF_MT_VIDEO_NOMINAL_RANGE, 0) << endl;
            if (w != 1104 || (h != 622 && h != 624))
                throw runtime_error("resolution");
        }
        else
        {
            ck(t->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate));
            ck(t->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch));
            ck(t->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bits));
            cout << rate << " Hz " << ch << " ch " << bits << " bits" << endl;
            if (bits != 16)
                throw runtime_error("audio");
        }
    };
    format();
    ofstream out(video ? "work/source.yuv" : "work/audio.pcm", ios::binary),
        pts(video ? "work/video.pts" : "work/audio.pts");
    int frames = 0;
    long long total = 0, first = 0, end = 0;
    vector<BYTE> raw;
    for (;;)
    {
        DWORD flags;
        LONGLONG ts;
        ComPtr<IMFSample> sm;
        ck(r->ReadSample(stream, 0, nullptr, &flags, &ts, &sm));
        if (flags & MF_SOURCE_READERF_ERROR)
            throw runtime_error("decode");
        if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)
            format();
        if (!sm)
        {
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
                break;
            continue;
        }
        LONGLONG dur;
        ck(sm->GetSampleDuration(&dur));
        if (!frames)
            first = ts;
        end = ts + dur;
        ComPtr<IMFMediaBuffer> buf;
        ck(sm->ConvertToContiguousBuffer(&buf));
        DWORD n;
        ComPtr<IMF2DBuffer> b2;
        if (video && SUCCEEDED(buf.As(&b2)))
        {
            ck(b2->GetContiguousLength(&n));
            raw.resize(n);
            ck(b2->ContiguousCopyTo(raw.data(), n));
        }
        else
        {
            BYTE *ptr;
            ck(buf->Lock(&ptr, nullptr, &n));
            raw.assign(ptr, ptr + n);
            ck(buf->Unlock());
        }
        if (video)
        {
            if (n != w * h * 3 / 2)
                throw runtime_error("stride");
            out.write((char *)raw.data(), w * 622);
            out.write((char *)raw.data() + w * h, w * 311);
            n = w * 933;
        }
        else
            out.write((char *)raw.data(), n);
        pts << ts << " " << dur << " " << n << "\n";
        total += n;
        frames++;
        if (!out || !pts)
            throw runtime_error("writing");
    }
    cout << "samples " << frames << " bytes " << total << " begin " << first << " end " << end << endl;
    if (video && frames != 3964)
        throw runtime_error("incomplete source");
    if (!video)
        ofstream("work/audio.fmt") << rate << " " << ch << " " << bits << " " << first << " " << total
                                   << endl;
}
int main()
try
{
    ck(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    ck(MFStartup(MF_VERSION));
    extract(false);
    extract(true);
    MFShutdown();
    CoUninitialize();
    return 0;
}
catch (exception &e)
{
    cerr << e.what() << endl;
    return 1;
}
