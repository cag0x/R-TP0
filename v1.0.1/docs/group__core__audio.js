var group__core__audio =
[
    [ "audio_capture.cpp", "audio__capture_8cpp.html", null ],
    [ "audio_file.cpp", "audio__file_8cpp.html", null ],
    [ "audio_play.cpp", "audio__play_8cpp.html", null ],
    [ "cfar.cpp", "cfar_8cpp.html", null ],
    [ "clips.cpp", "clips_8cpp.html", null ],
    [ "rty::audio::Device", "structrty_1_1audio_1_1Device.html", [
      [ "driver", "structrty_1_1audio_1_1Device.html#ab552f5b502667400ad8478333cb22eb1", null ],
      [ "is_default", "structrty_1_1audio_1_1Device.html#a0afa26ae296ec6c90f14161946a47d3e", null ],
      [ "name", "structrty_1_1audio_1_1Device.html#ad7454c973223f8c1a1b39f34ea34e7b8", null ],
      [ "output", "structrty_1_1audio_1_1Device.html#adcc7e86171e74fd02f335913ea601bf7", null ]
    ] ],
    [ "rty::audio::Capture", "classrty_1_1audio_1_1Capture.html", [
      [ "Impl", "structrty_1_1audio_1_1Capture_1_1Impl.html", [
        [ "on_data", "structrty_1_1audio_1_1Capture_1_1Impl.html#a7f15c4c7509376524ce6aa7826c4fc2c", null ],
        [ "device", "structrty_1_1audio_1_1Capture_1_1Impl.html#a6a4576187e62cbd23f6402ffec0a9edd", null ],
        [ "mutex", "structrty_1_1audio_1_1Capture_1_1Impl.html#a64c883bc24254476f8bc7ae1ef51e3f7", null ],
        [ "oldest", "structrty_1_1audio_1_1Capture_1_1Impl.html#aaad31ca748e0760d289a94d9a7062370", null ],
        [ "samples", "structrty_1_1audio_1_1Capture_1_1Impl.html#a418069412f276bcc264905205339d87b", null ],
        [ "sink", "structrty_1_1audio_1_1Capture_1_1Impl.html#a1afe9b0842b505526f1cb135476f8841", null ],
        [ "started", "structrty_1_1audio_1_1Capture_1_1Impl.html#aeacb1c6681963a6f6b3b188c028a8b56", null ]
      ] ],
      [ "Sink", "classrty_1_1audio_1_1Capture.html#af3a6a985e3c5efec55a6630d21c7a0fd", null ],
      [ "Capture", "classrty_1_1audio_1_1Capture.html#a71b52bfff4c0b9ec07dea758d2d0a57c", null ],
      [ "~Capture", "classrty_1_1audio_1_1Capture.html#a5fdec3d643db73098907ef870376500d", null ],
      [ "Capture", "classrty_1_1audio_1_1Capture.html#a372811e189b1e6a7fb7c3aae238aeaab", null ],
      [ "device_name", "classrty_1_1audio_1_1Capture.html#ae050baeb1358c82948b322d48e024e81", null ],
      [ "lose_for_test", "classrty_1_1audio_1_1Capture.html#a1643352c446427cd962db918f48a9a7d", null ],
      [ "lost", "classrty_1_1audio_1_1Capture.html#af72add3171118bc412a483c1168c5942", null ],
      [ "operator=", "classrty_1_1audio_1_1Capture.html#a45fc069cbdefceb327fcc16867d1c2a5", null ],
      [ "running", "classrty_1_1audio_1_1Capture.html#a90f1cb6cf0789f552e9c3af18f949e12", null ],
      [ "start", "classrty_1_1audio_1_1Capture.html#a18961aff46e4694d9285bab6c10b2269", null ],
      [ "start_loopback", "classrty_1_1audio_1_1Capture.html#a14f37bcd7271e0618463cfd2db4eebd5", null ],
      [ "stop", "classrty_1_1audio_1_1Capture.html#a5a9c1bba0c2f48e3c532aad7c33f2884", null ],
      [ "take", "classrty_1_1audio_1_1Capture.html#ac3cee013a18383c07199c8f13bd8c76f", null ],
      [ "impl_", "classrty_1_1audio_1_1Capture.html#a41df434372a38202f81745f013246ae8", null ],
      [ "MAX_SECONDS", "classrty_1_1audio_1_1Capture.html#a5049114c45ea7bd30f7579e3c2771891", null ]
    ] ],
    [ "rty::audio::CfarConfig", "structrty_1_1audio_1_1CfarConfig.html", [
      [ "Method", "structrty_1_1audio_1_1CfarConfig.html#aa529df068ae063d86ccd38f230dbb232", [
        [ "CA", "structrty_1_1audio_1_1CfarConfig.html#aa529df068ae063d86ccd38f230dbb232a3e8d115eb4b32b9e9479f387dbe14ee1", null ],
        [ "GO", "structrty_1_1audio_1_1CfarConfig.html#aa529df068ae063d86ccd38f230dbb232a3d6954dd72e53b9015d2a6e6546058f8", null ],
        [ "SO", "structrty_1_1audio_1_1CfarConfig.html#aa529df068ae063d86ccd38f230dbb232a98d0360b392de5f1d53acdd6489b6e88", null ],
        [ "OS", "structrty_1_1audio_1_1CfarConfig.html#aa529df068ae063d86ccd38f230dbb232a17bc10091293fdc562a6db69940ee924", null ]
      ] ],
      [ "delay_ms", "structrty_1_1audio_1_1CfarConfig.html#a8cc7fe56f6a88293e3a233c71f09ae0d", null ],
      [ "lag_reference", "structrty_1_1audio_1_1CfarConfig.html#aab835d1b449cb271fb9eae05a28d9615", null ],
      [ "lead_cells", "structrty_1_1audio_1_1CfarConfig.html#ac36bba097e086e76c01b7e25b394da80", null ],
      [ "lead_guard", "structrty_1_1audio_1_1CfarConfig.html#a3350d5c44fe12042355f69f101668846", null ],
      [ "lead_reference", "structrty_1_1audio_1_1CfarConfig.html#a986b923aed49ed1bcb4bf7706d87dc82", null ],
      [ "band_filter", "structrty_1_1audio_1_1CfarConfig.html#a6089e0c0cb1c6131ec3876784107bb7a", null ],
      [ "guard_cells", "structrty_1_1audio_1_1CfarConfig.html#a14cda64833d6ad615c358c0770fe7774", null ],
      [ "lookahead_ms", "structrty_1_1audio_1_1CfarConfig.html#a09a5284c4707439c5ffff0706f782c8a", null ],
      [ "method", "structrty_1_1audio_1_1CfarConfig.html#a059ea79558896e08853da85c736257fb", null ],
      [ "min_level_db", "structrty_1_1audio_1_1CfarConfig.html#aea5c5b5272c398dc8e1ee580dfac997f", null ],
      [ "os_rank_percent", "structrty_1_1audio_1_1CfarConfig.html#a660081d59f548c1704e738e62722c276", null ],
      [ "pfa_exponent", "structrty_1_1audio_1_1CfarConfig.html#a1e1bffe50596cf3d5d794363e9b9748d", null ],
      [ "reference_cells", "structrty_1_1audio_1_1CfarConfig.html#a3e36805afabc2bbc3397098804a2d338", null ]
    ] ],
    [ "rty::audio::CfarStats", "structrty_1_1audio_1_1CfarStats.html", [
      [ "alarm", "structrty_1_1audio_1_1CfarStats.html#adcb72c2a3672e21fd1dc89427dc2954d", null ],
      [ "alarms", "structrty_1_1audio_1_1CfarStats.html#ae9e9c6dbfcb08b7e217346daabbaf4d7", null ],
      [ "cells", "structrty_1_1audio_1_1CfarStats.html#a8541d6cd0037368ac3ad69c530828a92", null ],
      [ "cut_db", "structrty_1_1audio_1_1CfarStats.html#a10b7dcbf4e342a12839bde4c570808c1", null ],
      [ "in_clip", "structrty_1_1audio_1_1CfarStats.html#a7085ba752669684d49907d13140de4f9", null ],
      [ "threshold_db", "structrty_1_1audio_1_1CfarStats.html#a4309d9fb822f0b729b8cf2bb38c50bf7", null ]
    ] ],
    [ "rty::audio::CellTrace", "structrty_1_1audio_1_1CellTrace.html", [
      [ "alarm", "structrty_1_1audio_1_1CellTrace.html#a3648c37344de06ea98943cdb1bb56ccf", null ],
      [ "power_db", "structrty_1_1audio_1_1CellTrace.html#a8c274052ab036a2b613f4ca9586ec241", null ],
      [ "threshold_db", "structrty_1_1audio_1_1CellTrace.html#a85ef9b71314c8d2dce6eb149cccb1e30", null ]
    ] ],
    [ "rty::audio::CfarDetector", "classrty_1_1audio_1_1CfarDetector.html", [
      [ "Impl", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html", [
        [ "Impl", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a044fb6dc49518ee04132a6e74d73ffae", null ],
        [ "advance", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a8f1935fcea16928bb2a62db76750a2e2", null ],
        [ "alpha_for", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#acb1c6f93910200c0ef7919b9f5228ceb", null ],
        [ "cell_done", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#aa35e1b1d3347d0e1bce43083bcbacd96", null ],
        [ "alpha", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a69c0deff5cffc6e4aeeb06216c3c42c9", null ],
        [ "c", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a287c90fae2f01298e75a35dce1c37a03", null ],
        [ "cell_audio", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#ad0b8d873454d891ae0e00c26b62ff2e7", null ],
        [ "cell_samples", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#ab1f91e63519a1d654d435c822921795f", null ],
        [ "cut", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#ac3ef600aa23cf7a434c224317eec20b8", null ],
        [ "decided", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a0449041ea41e9de6343b8289baa8a13e", null ],
        [ "filtered", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a1e4a3c1f1d903042afcc9fddeb54f26c", null ],
        [ "hpf", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#abb54717436b2b42a1e96ed2eb1bd63eb", null ],
        [ "k", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#ac0d2af13593698bf20f298661b23966c", null ],
        [ "last_alarm", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a028ee7f1a14f5ae59e83675815fa5d40", null ],
        [ "lpf", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a89258dd38d8f562d7e6aaf2c91776b24", null ],
        [ "n", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#ab98b3beadc29f312f1113c73bc10bd14", null ],
        [ "partial_alpha", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#ab0aaa4e59648efb53b297809bddce111", null ],
        [ "powers", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#afa7026261ef586f10454edeff53da1c2", null ],
        [ "stats", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a2cbb4a863b0cae444521e604b2f79020", null ],
        [ "trace", "structrty_1_1audio_1_1CfarDetector_1_1Impl.html#a1b2656f9a108d4d427631b0a9ebc494d", null ]
      ] ],
      [ "CfarDetector", "classrty_1_1audio_1_1CfarDetector.html#a109f98831922037e10a563478dbd3447", null ],
      [ "CfarDetector", "classrty_1_1audio_1_1CfarDetector.html#aea6ed479f63320f4e84c93d1ff562a58", null ],
      [ "feed", "classrty_1_1audio_1_1CfarDetector.html#a9a9ccc30b9c7920ca5ab25b44f1d6c43", null ],
      [ "operator=", "classrty_1_1audio_1_1CfarDetector.html#a0aca72776720a9b4d4071485b64a409b", null ],
      [ "reset", "classrty_1_1audio_1_1CfarDetector.html#a53095706a02d3a4f04d1673e64ba7d54", null ],
      [ "set_trace", "classrty_1_1audio_1_1CfarDetector.html#abf941ef5d753fb6f2feef1e5923fa9c3", null ],
      [ "stats", "classrty_1_1audio_1_1CfarDetector.html#ade4199fd725e26a013af2425d6e2949c", null ],
      [ "impl_", "classrty_1_1audio_1_1CfarDetector.html#a0ddefb3b8235d5e6c21b84deb228c753", null ]
    ] ],
    [ "rty::audio::SpeechDetector", "classrty_1_1audio_1_1SpeechDetector.html", [
      [ "SpeechDetector", "classrty_1_1audio_1_1SpeechDetector.html#abe030af2dc99504c48f08527a6e3b495", null ],
      [ "feed", "classrty_1_1audio_1_1SpeechDetector.html#a350a5577afdba73189aeb4ede007ca02", null ],
      [ "set_trace", "classrty_1_1audio_1_1SpeechDetector.html#a42a843b612f8c13584d6ab7840fe1503", null ],
      [ "stats", "classrty_1_1audio_1_1SpeechDetector.html#aa961cc6fb701ba3e3b3f5f44f5a2bcb4", null ],
      [ "cfar_", "classrty_1_1audio_1_1SpeechDetector.html#a6606c0899829d05fc1f235875bed329b", null ],
      [ "chain_", "classrty_1_1audio_1_1SpeechDetector.html#a82a4829b7aa55a525b2c8c909420fdb4", null ]
    ] ],
    [ "rty::audio::ClipConfig", "structrty_1_1audio_1_1ClipConfig.html", [
      [ "backlog_ms", "structrty_1_1audio_1_1ClipConfig.html#adb93a337c37c5618b6ebd528ee8f69a1", null ],
      [ "cell_ms", "structrty_1_1audio_1_1ClipConfig.html#a3abe43da8bf8129ec1a0e9b98c093075", null ],
      [ "max_ms", "structrty_1_1audio_1_1ClipConfig.html#a47fdb6666fe00a32b7db1b742f3ca21e", null ],
      [ "min_clip_ms", "structrty_1_1audio_1_1ClipConfig.html#a0b541f3261f386693165d3174c3b8a3e", null ],
      [ "min_speech_ms", "structrty_1_1audio_1_1ClipConfig.html#a24e03cb2eda247444639298135404e03", null ],
      [ "overlap_ms", "structrty_1_1audio_1_1ClipConfig.html#a311c65c73b523bf176189e99080fc2cf", null ],
      [ "post_ms", "structrty_1_1audio_1_1ClipConfig.html#a381a65727fe91b7df9d729b8975b77b5", null ]
    ] ],
    [ "rty::audio::Clip", "structrty_1_1audio_1_1Clip.html", [
      [ "overlapped", "structrty_1_1audio_1_1Clip.html#a3ee81df977ca47b190a3db2db9f70533", null ],
      [ "samples", "structrty_1_1audio_1_1Clip.html#a0ad2ca42e8e2216aaa3204d84b755f06", null ],
      [ "speech_end_ms", "structrty_1_1audio_1_1Clip.html#a696e0680dd379c34205f4d259c2523fa", null ],
      [ "speech_ms", "structrty_1_1audio_1_1Clip.html#a5d4b13da773eecda5d018bbe6953f3ca", null ],
      [ "start_ms", "structrty_1_1audio_1_1Clip.html#a51fb5270b431591a188a47ef82524b91", null ],
      [ "talk_continues", "structrty_1_1audio_1_1Clip.html#a24bdfd1affbc6669747657a21fead874", null ]
    ] ],
    [ "rty::audio::ClipMaker", "classrty_1_1audio_1_1ClipMaker.html", [
      [ "Impl", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html", [
        [ "Impl", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a8221013de910bbf7928cb014222fc6ff", null ],
        [ "finish", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a9accdd89c818c6427a2eec90cc3e49d8", null ],
        [ "segment", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a5806f1d568f13a6fe9d4b37dc50e03ba", null ],
        [ "active", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#aa84b392401b73ac2e0b17761be3ec462", null ],
        [ "backlog", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a6e2ed9b0f09ba61c5de174a4359c3a83", null ],
        [ "c", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#acefc458cab0a6c4cf5419302090a1ac9", null ],
        [ "cell_samples", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a515f4d46a02d2f4a28f92b9e16c298de", null ],
        [ "clip", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a10d363951140c3d52e7e3a71eec3c184", null ],
        [ "clip_cells", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a250a6b057c3fc51a10c5a55351a1bf93", null ],
        [ "decided", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#aa4c2cc870cfa4db2bd036e2129bb310d", null ],
        [ "history", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#ab3791103dc9e2c5fa0dc3f6c52a83eab", null ],
        [ "quiet_cells", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a8e06608a162c6b17b0b75e94d0664e52", null ],
        [ "sent_end_ms", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#a6d9b1fea725df82fb8b5d8bf6d161596", null ],
        [ "tail_in_backlog", "structrty_1_1audio_1_1ClipMaker_1_1Impl.html#aba5aae090ffc89ee4d4040572e8bec7d", null ]
      ] ],
      [ "ClipMaker", "classrty_1_1audio_1_1ClipMaker.html#ab494a79aacdfb939e9a4f6fe653f0633", null ],
      [ "ClipMaker", "classrty_1_1audio_1_1ClipMaker.html#a766a9b33b570c5c02d2c239b3f694cf3", null ],
      [ "cell", "classrty_1_1audio_1_1ClipMaker.html#a62f458f98fd546f55a30f10cc7971b0a", null ],
      [ "in_clip", "classrty_1_1audio_1_1ClipMaker.html#aed11b24adb62bd4773fecdda8c3c0817", null ],
      [ "operator=", "classrty_1_1audio_1_1ClipMaker.html#aebd361439a7fd8a0ca01c36865e86b7e", null ],
      [ "impl_", "classrty_1_1audio_1_1ClipMaker.html#a8d6119aae97da48e1e663a88969ae8d8", null ]
    ] ],
    [ "rty::audio::Chain", "classrty_1_1audio_1_1Chain.html", [
      [ "Impl", "structrty_1_1audio_1_1Chain_1_1Impl.html", [
        [ "Impl", "structrty_1_1audio_1_1Chain_1_1Impl.html#a62e69a2938c5ef2d914bcbec35efb1a8", null ],
        [ "cell_samples", "structrty_1_1audio_1_1Chain_1_1Impl.html#aef3c0dfe83d7764f742eb471467b8b8d", null ],
        [ "cleaned", "structrty_1_1audio_1_1Chain_1_1Impl.html#aca72cda64ed7dc6d0f80bc83bc1a8e12", null ],
        [ "clip_audio", "structrty_1_1audio_1_1Chain_1_1Impl.html#ac80a2bc261dd9e0339787bca44fcfab8", null ],
        [ "clips", "structrty_1_1audio_1_1Chain_1_1Impl.html#a4bbd0495b8ea35ce6a663892272d8bea", null ],
        [ "decisions", "structrty_1_1audio_1_1Chain_1_1Impl.html#ad9204a72bec66174682fcfabb7789aa9", null ],
        [ "denoise_clips", "structrty_1_1audio_1_1Chain_1_1Impl.html#acfbbb59684984380a787dd7f241e7b26", null ],
        [ "denoiser", "structrty_1_1audio_1_1Chain_1_1Impl.html#adb50d3bf004d1908fa4affa4618a5292", null ],
        [ "detectors", "structrty_1_1audio_1_1Chain_1_1Impl.html#a7cd42dd3a8db7b0f639f1b79c0072b4c", null ],
        [ "skip", "structrty_1_1audio_1_1Chain_1_1Impl.html#a6959dbce5ee46ee5af0379bd762094ef", null ],
        [ "speech", "structrty_1_1audio_1_1Chain_1_1Impl.html#a690e2d0b97473daec2b91f7918abf26d", null ]
      ] ],
      [ "Chain", "classrty_1_1audio_1_1Chain.html#a7165deda3619a5f488ee597e9522e33e", null ],
      [ "Chain", "classrty_1_1audio_1_1Chain.html#a2cf5d65c2a0283d7329f040e15b4aafa", null ],
      [ "feed", "classrty_1_1audio_1_1Chain.html#ac52c50aba846923ef9aef4110922e78c", null ],
      [ "in_clip", "classrty_1_1audio_1_1Chain.html#a2f1a9b3d129e430726b59d71fca6bbe0", null ],
      [ "operator=", "classrty_1_1audio_1_1Chain.html#ac16e620d5b295b4ed487ddcc95855276", null ],
      [ "impl_", "classrty_1_1audio_1_1Chain.html#a67dec784fb9738df20867ba66e800c35", null ]
    ] ],
    [ "rty::audio::Detector", "classrty_1_1audio_1_1Detector.html", [
      [ "feed", "classrty_1_1audio_1_1Detector.html#a7074f1d6e75a0ad1f90f805bf69eba61", null ],
      [ "reset", "classrty_1_1audio_1_1Detector.html#a6cea7d7bf14061947aa9960892bb53e8", null ]
    ] ],
    [ "rty::audio::Denoiser", "classrty_1_1audio_1_1Denoiser.html", [
      [ "delay_samples", "classrty_1_1audio_1_1Denoiser.html#a671e88ff4ff5c52f61504d4f888bc81a", null ],
      [ "process", "classrty_1_1audio_1_1Denoiser.html#a7e714af13bb9e4ec5d28b3dc574af65c", null ],
      [ "reset", "classrty_1_1audio_1_1Denoiser.html#ae1f7544e43d3ba37c5927314e8f55101", null ]
    ] ],
    [ "rty::audio::Driver", "group__core__audio.html#ga5e382cae24e2abb620a31b14fd5b4596", [
      [ "rty::audio::Driver::Wasapi", "group__core__audio.html#gga5e382cae24e2abb620a31b14fd5b4596ae0056fbfaeed1f67b0ab983ff74429bd", null ],
      [ "rty::audio::Driver::DirectSound", "group__core__audio.html#gga5e382cae24e2abb620a31b14fd5b4596a60c345a5a6e5f94b1e75bf212494a4bf", null ],
      [ "rty::audio::Driver::Mme", "group__core__audio.html#gga5e382cae24e2abb620a31b14fd5b4596a4a3bc04657d9e1aaa46b506613da44cc", null ]
    ] ],
    [ "rty::audio::cfar_alpha", "group__core__audio.html#ga8e7c67f66bc7076b60836456453137da", null ],
    [ "rty::audio::driver_name", "group__core__audio.html#gadea4b843d145475482ebda1575cf524d", null ],
    [ "rty::audio::list_devices", "group__core__audio.html#ga3c54bc03c287df03fb990763d828eae4", null ],
    [ "rty::audio::play_file", "group__core__audio.html#gacd7e8f0e8821fb5395bbfaeeafa2d1e1", null ],
    [ "rty::audio::playing", "group__core__audio.html#gacdfebab135fa6eaad967f1522144400e", null ],
    [ "rty::audio::read_file", "group__core__audio.html#gab79a32dba60fd3d5033e33539c0fccd0", null ],
    [ "rty::audio::stop_playing", "group__core__audio.html#ga12b90e51ae85c4b407eed836ea4b9858", null ],
    [ "rty::audio::write_wav", "group__core__audio.html#gab396d250ecf7ccd0391259ffd147917e", null ],
    [ "rty::audio::SAMPLE_RATE", "group__core__audio.html#ga875426e86ef095e91b62045eb5c25f29", null ]
];