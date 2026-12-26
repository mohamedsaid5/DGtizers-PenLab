#pragma once
// Immutable HTTPS targets from vendor support indexes, 2026-12.
// Indexed by built-in catalogue id. Never open a driver URL supplied by a device or edit.
namespace vendor_pages {
enum Page { Centre, Product, Support };
struct Route {const char *maker, *url, *centre, *search; Page page;};
inline constexpr Route book[] = {
    {"XPPen", "https://www.xp-pen.com/download/star-g960s-plus.html", "https://www.xp-pen.com/download", "StarG960S-Plus", Product}, // 0
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "HS610", Centre}, // 1
    {"XPPen", "https://www.xp-pen.com/download/deco-01-v2.html", "https://www.xp-pen.com/download", "Deco01v2", Product}, // 2
    {"XPPen", "https://www.xp-pen.com/download/deco-mini7.html", "https://www.xp-pen.com/download", "DecoMini7", Product}, // 3
    {"ugee", "https://www.ugee.com/download/m908", "https://www.ugee.com/download", "M908", Product}, // 4
    {"XPPen", "https://www.xp-pen.com/download/deco-mini7-v2.html", "https://www.xp-pen.com/download", "DecoMini7V2", Product}, // 5
    {"XPPen", "https://www.xp-pen.com/download/deco-640.html", "https://www.xp-pen.com/download", "IT640", Product}, // 6
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT430", Product}, // 7
    {"XPPen", "https://www.xp-pen.com/download/deco-01-v3.html", "https://www.xp-pen.com/download", "Deco01v3", Product}, // 8
    {"DigiDraw", "https://www.digidraw.com/Download/TuringLiteSeries", "https://www.digidraw.com/Download/index.aspx", "T611", Product}, // 9
    {"DigiDraw", "https://www.digidraw.com/Download/TW610TW410", "https://www.digidraw.com/Download/index.aspx", "TW610", Product}, // 10
    {"VEIKK", "https://veikk.com/pages/download", "https://veikk.com/pages/download", "VK640", Centre}, // 11
    {"DigiDraw", "https://www.digidraw.com/Download/TuringLiteSeries", "https://www.digidraw.com/Download/index.aspx", "T411", Product}, // 12
    {"DigiDraw", "https://www.digidraw.com/Download/T610T410", "https://www.digidraw.com/Download/index.aspx", "T410", Product}, // 13
    {"DigiDraw", "https://www.digidraw.com/Download/TW610TW410", "https://www.digidraw.com/Download/index.aspx", "TW410", Product}, // 14
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "T1060K", Centre}, // 15
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT640", Product}, // 16
    {"VEIKK", "https://veikk.com/pages/download", "https://veikk.com/pages/download", "VK1060", Centre}, // 17
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "T430K", Centre}, // 18
    {"DigiDraw", "https://www.digidraw.com/Download/T610T410", "https://www.digidraw.com/Download/index.aspx", "T610", Product}, // 19
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "T640K", Centre}, // 20
    {"VEIKK", "https://veikk.com/pages/download", "https://veikk.com/pages/download", "VK430", Centre}, // 21
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-6100K", Centre}, // 22
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-4100K-N", Centre}, // 23
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-4100WLK-N", Centre}, // 24
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "HS611", Centre}, // 25
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H641P", Centre}, // 26
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT1060", Product}, // 27
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "L310", Centre}, // 28
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "L610", Centre}, // 29
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "RTE-100", Centre}, // 30
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTC6110WLW1B", Centre}, // 31
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H951P", Centre}, // 32
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-4100WLE-N", Centre}, // 33
    {"XPPen", "https://www.xp-pen.com/download/deco-01-v3.html", "https://www.xp-pen.com/download", "Deco01v3", Product}, // 34
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H1060P", Centre}, // 35
    {"XPPen", "https://www.xp-pen.com/download/deco-01-v3.html", "https://www.xp-pen.com/download", "Deco01v3", Product}, // 36
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTC4110WLW1B", Centre}, // 37
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTK470", Centre}, // 38
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-gen-2-series.html", "https://www.xp-pen.com/download", "MT1592B", Product}, // 39
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTK670", Centre}, // 40
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H420X", Centre}, // 41
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTH-660-N", Centre}, // 42
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTK870", Centre}, // 43
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H1061P", Centre}, // 44
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-gen-2-series.html", "https://www.xp-pen.com/download", "MT0962B", Product}, // 45
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-gen-2-series.html", "https://www.xp-pen.com/download", "MT1172B", Product}, // 46
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "BPH0812W-A", Centre}, // 47
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "BPH1212W-A", Centre}, // 48
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "BPH1212W-A", Centre}, // 49
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "BT-101C", Centre}, // 50
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS1563", Centre}, // 51
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-16-gen-2.html", "https://www.xp-pen.com/download", "MD160QH", Product}, // 52
    {"XPPen", "https://www.xp-pen.com/download/artist-15-6-pro-v2.html", "https://www.xp-pen.com/download", "MD160FH", Product}, // 53
    {"DigiDraw", "https://www.digidraw.com/Download/D1401", "https://www.digidraw.com/Download/index.aspx", "D1401", Product}, // 54
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-14-gen-2.html", "https://www.xp-pen.com/download", "MD140FH", Product}, // 55
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTK-1660/K0-BX", Centre}, // 56
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-19-gen-2.html", "https://www.xp-pen.com/download", "MD180UH", Product}, // 57
    {"XPPen", "https://www.xp-pen.com/download/artist-22-plus.html", "https://www.xp-pen.com/download", "MD220FH", Product}, // 58
    {"XPPen", "https://www.xp-pen.com/download/artist-13-3-pro-v2.html", "https://www.xp-pen.com/download", "MD130FH", Product}, // 59
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTC141", Centre}, // 60
    {"ugee", "https://www.ugee.com/download/ue16", "https://www.ugee.com/download", "UE16", Product}, // 61
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "Huion Kamvas Pro 12", Centre}, // 62
    {"DigiDraw", "https://www.digidraw.com/Download/D1901T", "https://www.digidraw.com/Download/index.aspx", "D1901T", Product}, // 63
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTC121", Centre}, // 64
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "Kamvas 13 (Gen 3)", Centre}, // 65
    {"XPPen", "https://www.xp-pen.com/download/artist-ultra-16.html", "https://www.xp-pen.com/download", "MD160UH", Product}, // 66
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-24-gen-2-4k.html", "https://www.xp-pen.com/download", "MD240UH", Product}, // 67
    {"XPPen", "https://www.xp-pen.com/download/artist-16-3rd.html", "https://www.xp-pen.com/download", "CD161FH", Product}, // 68
    {"XPPen", "https://www.xp-pen.com/download-1068.html", "https://www.xp-pen.com/download", "CD160FH", Product}, // 69
    {"XPPen", "https://www.xp-pen.com/download/artist-12-3rd.html", "https://www.xp-pen.com/download", "CD121FH", Product}, // 70
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTH134", Centre}, // 71
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTK168", Centre}, // 72
    {"ugee", "https://www.ugee.com/download/ue12plus", "https://www.ugee.com/download", "UE12 PLUS", Product}, // 73
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "P70", Centre}, // 74
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-22-gen-2.html", "https://www.xp-pen.com/download", "MD220QH", Product}, // 75
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTH135K0B", Centre}, // 76
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTK246", Centre}, // 77
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT1602", Centre}, // 78
    {"XPPen", "https://www.xp-pen.com/download/ack05.html", "https://www.xp-pen.com/download", "ACK05", Product}, // 79
    {"XPPen", "https://www.xp-pen.com/download/magic-pro-13.html", "https://www.xp-pen.com/download", "MDP1311", Support}, // 80
    {"XPPen", "https://www.xp-pen.com/download/star-g960s.html", "https://www.xp-pen.com/download", "StarG960S", Product}, // 81
    {"XPPen", "https://www.xp-pen.com/download/star-g640s.html", "https://www.xp-pen.com/download", "StarG640S", Product}, // 82
    {"XPPen", "https://www.xp-pen.com/download/star-g640.html", "https://www.xp-pen.com/download", "StarG640", Product}, // 83
    {"XPPen", "https://www.xp-pen.com/download/star-g540.html", "https://www.xp-pen.com/download", "StarG540", Product}, // 84
    {"XPPen", "https://www.xp-pen.com/download/star-g430s.html", "https://www.xp-pen.com/download", "StarG430S", Product}, // 85
    {"XPPen", "https://www.xp-pen.com/download/star-06c.html", "https://www.xp-pen.com/download", "Star06c", Product}, // 86
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-sw-mw.html", "https://www.xp-pen.com/download", "DecoProSw", Product}, // 87
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-sw-mw.html", "https://www.xp-pen.com/download", "DecoProMW", Product}, // 88
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-s-m.html", "https://www.xp-pen.com/download", "DecoProS", Product}, // 89
    {"XPPen", "https://www.xp-pen.com/download/deco-pro-s-m.html", "https://www.xp-pen.com/download", "DecoProM", Product}, // 90
    {"XPPen", "https://www.xp-pen.com/download/deco-mw.html", "https://www.xp-pen.com/download", "IT850B-P", Product}, // 91
    {"XPPen", "https://www.xp-pen.com/download/deco-mw.html", "https://www.xp-pen.com/download", "IT850B-BE", Product}, // 92
    {"XPPen", "https://www.xp-pen.com/download/deco-mw.html", "https://www.xp-pen.com/download", "IT850B-BK", Product}, // 93
    {"XPPen", "https://www.xp-pen.com/download/deco-mw.html", "https://www.xp-pen.com/download", "IT850B-G", Product}, // 94
    {"XPPen", "https://www.xp-pen.com/download/deco-mini4.html", "https://www.xp-pen.com/download", "DecoMini4", Product}, // 95
    {"XPPen", "https://www.xp-pen.com/download/deco-m.html", "https://www.xp-pen.com/download", "IT850_PK", Product}, // 96
    {"XPPen", "https://www.xp-pen.com/download/deco-m.html", "https://www.xp-pen.com/download", "IT850_G", Product}, // 97
    {"XPPen", "https://www.xp-pen.com/download/deco-m.html", "https://www.xp-pen.com/download", "IT850_BE", Product}, // 98
    {"XPPen", "https://www.xp-pen.com/download/deco-m.html", "https://www.xp-pen.com/download", "IT850_BK", Product}, // 99
    {"XPPen", "https://www.xp-pen.com/download/deco-lw.html", "https://www.xp-pen.com/download", "IT1060B-PK", Product}, // 100
    {"XPPen", "https://www.xp-pen.com/download/deco-lw.html", "https://www.xp-pen.com/download", "IT1060B-G", Product}, // 101
    {"XPPen", "https://www.xp-pen.com/download/deco-lw.html", "https://www.xp-pen.com/download", "IT1060B-BE", Product}, // 102
    {"XPPen", "https://www.xp-pen.com/download/deco-lw.html", "https://www.xp-pen.com/download", "IT1060B-BK", Product}, // 103
    {"XPPen", "https://www.xp-pen.com/download/deco-l.html", "https://www.xp-pen.com/download", "IT1060_BK", Product}, // 104
    {"XPPen", "https://www.xp-pen.com/download/deco-l.html", "https://www.xp-pen.com/download", "IT1060_PK", Product}, // 105
    {"XPPen", "https://www.xp-pen.com/download/deco-l.html", "https://www.xp-pen.com/download", "IT1060_BE", Product}, // 106
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT430", Product}, // 107
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT430", Product}, // 108
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT430", Product}, // 109
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT640", Product}, // 110
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT640", Product}, // 111
    {"XPPen", "https://www.xp-pen.com/download/deco-fun.html", "https://www.xp-pen.com/download", "CT640", Product}, // 112
    {"XPPen", "https://www.xp-pen.com/download/deco-02.html", "https://www.xp-pen.com/download", "Deco02", Product}, // 113
    {"XPPen", "https://www.xp-pen.com/download/deco-01-v2.html", "https://www.xp-pen.com/download", "Deco01v2_PK", Product}, // 114
    {"XPPen", "https://www.xp-pen.com/download/deco-01-v2.html", "https://www.xp-pen.com/download", "Deco01v2_G", Product}, // 115
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "BPH1212W-K02A", Centre}, // 116
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTH-860N", Centre}, // 117
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTH-460K0B", Centre}, // 118
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTH-860P", Centre}, // 119
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "PTH-660P", Centre}, // 120
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-4100WLK-M2", Centre}, // 121
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-6100WLK-N", Centre}, // 122
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-6100WLE-N", Centre}, // 123
    {"VEIKK", "https://veikk.com/pages/download", "https://veikk.com/pages/download", "VO1060", Centre}, // 124
    {"VEIKK", "https://veikk.com/pages/download", "https://veikk.com/pages/download", "VK640", Centre}, // 125
    {"ugee", "https://www.ugee.com/download/q8w", "https://www.ugee.com/download", "Q8W", Product}, // 126
    {"ugee", "https://www.ugee.com/download/s1060w", "https://www.ugee.com/download", "S640", Product}, // 127
    {"ugee", "https://www.ugee.com/download/s1060w", "https://www.ugee.com/download", "S640", Product}, // 128
    {"ugee", "https://www.ugee.com/download/s1060w", "https://www.ugee.com/download", "S640", Product}, // 129
    {"ugee", "https://www.ugee.com/download/q6", "https://www.ugee.com/download", "Q6", Product}, // 130
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-472", Centre}, // 131
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "CTL-672/K2-F", Centre}, // 132
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "WH1409-V2", Centre}, // 133
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "WH1409", Centre}, // 134
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "X10", Centre}, // 135
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "New 1060 PLUS", Centre}, // 136
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "RTS-300", Centre}, // 137
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "RTP-700", Centre}, // 138
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "RTM-500", Centre}, // 139
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "KD200", Centre}, // 140
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H610X", Centre}, // 141
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H580X", Centre}, // 142
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H1161", Centre}, // 143
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "G930L", Centre}, // 144
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H950P", Centre}, // 145
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "Q620M", Centre}, // 146
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "Q630M", Centre}, // 147
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "HS64-chips", Centre}, // 148
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "HS64", Centre}, // 149
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H610PRO", Centre}, // 150
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H58L", Centre}, // 151
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "H420", Centre}, // 152
    {"GAOMON", "https://www.gaomon.cn/download", "https://www.gaomon.cn/download", "M5", Centre}, // 153
    {"XPPen", "https://www.xp-pen.com/download/artist-ultra-14.html", "https://www.xp-pen.com/download", "MD140QH", Product}, // 154
    {"XPPen", "https://www.xp-pen.com/download/innovator-16.html", "https://www.xp-pen.com/download", "ID160F", Product}, // 155
    {"XPPen", "https://www.xp-pen.com/download/artist-16.html", "https://www.xp-pen.com/download", "Artist16", Product}, // 156
    {"XPPen", "https://www.xp-pen.com/download/artist-13-3-pro.html", "https://www.xp-pen.com/download", "XP-Pen Artist13.3 Pro (Holiday Edition)", Product}, // 157
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-27-gen-2.html", "https://www.xp-pen.com/download", "MD270UH", Product}, // 158
    {"XPPen", "https://www.xp-pen.com/download/artist-22r-pro.html", "https://www.xp-pen.com/download", "Artist22RPro", Product}, // 159
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-16tp.html", "https://www.xp-pen.com/download", "MD160U", Product}, // 160
    {"XPPen", "https://www.xp-pen.com/download/artist-pro-16.html", "https://www.xp-pen.com/download", "ID160F-E", Product}, // 161
    {"XPPen", "https://www.xp-pen.com/download/artist-24-pro.html", "https://www.xp-pen.com/download", "Artist24Pro", Product}, // 162
    {"XPPen", "https://www.xp-pen.com/download/artist-22-2nd-generation.html", "https://www.xp-pen.com/download", "CD220F", Product}, // 163
    {"XPPen", "https://www.xp-pen.com/download/artist-16-2nd-generation.html", "https://www.xp-pen.com/download", "CD160FH_PK", Product}, // 164
    {"XPPen", "https://www.xp-pen.com/download/artist-16-2nd-generation.html", "https://www.xp-pen.com/download", "CD160FH_G", Product}, // 165
    {"XPPen", "https://www.xp-pen.com/download/artist-16-2nd-generation.html", "https://www.xp-pen.com/download", "CD160FH_BE", Product}, // 166
    {"XPPen", "https://www.xp-pen.com/download/artist-16-2nd-generation.html", "https://www.xp-pen.com/download", "CD160FH_BK", Product}, // 167
    {"XPPen", "https://www.xp-pen.com/download/artist-15-6-pro.html", "https://www.xp-pen.com/download", "Artist15.6 Pro", Product}, // 168
    {"XPPen", "https://www.xp-pen.com/download/artist-15-6.html", "https://www.xp-pen.com/download", "Artist15.6", Product}, // 169
    {"XPPen", "https://www.xp-pen.com/download/artist-13-3-v2.html", "https://www.xp-pen.com/download", "Artist13.3 V2", Product}, // 170
    {"XPPen", "https://www.xp-pen.com/download/artist-13-3-pro.html", "https://www.xp-pen.com/download", "Artist13.3 Pro", Product}, // 171
    {"XPPen", "https://www.xp-pen.com/download/artist-13-2nd-generation.html", "https://www.xp-pen.com/download", "CD130FH_G", Product}, // 172
    {"XPPen", "https://www.xp-pen.com/download/artist-13-2nd-generation.html", "https://www.xp-pen.com/download", "CD130FH_BE", Product}, // 173
    {"XPPen", "https://www.xp-pen.com/download/artist-13-2nd-generation.html", "https://www.xp-pen.com/download", "CD130FH_BK", Product}, // 174
    {"XPPen", "https://www.xp-pen.com/download/artist-13-2nd-generation.html", "https://www.xp-pen.com/download", "CD130FH-PK", Product}, // 175
    {"XPPen", "https://www.xp-pen.com/download/artist-12pro.html", "https://www.xp-pen.com/download", "Artist12Pro", Product}, // 176
    {"XPPen", "https://www.xp-pen.com/download-1055.html", "https://www.xp-pen.com/download", "CD120FH", Product}, // 177
    {"XPPen", "https://www.xp-pen.com/download/artist-12-2nd-generation.html", "https://www.xp-pen.com/download", "CD120FH_PK", Product}, // 178
    {"XPPen", "https://www.xp-pen.com/download/artist-12-2nd-generation.html", "https://www.xp-pen.com/download", "CD120FH_G", Product}, // 179
    {"XPPen", "https://www.xp-pen.com/download/artist-12-2nd-generation.html", "https://www.xp-pen.com/download", "CD120FH_BE", Product}, // 180
    {"XPPen", "https://www.xp-pen.com/download/artist-12-2nd-generation.html", "https://www.xp-pen.com/download", "CD120FH_BK", Product}, // 181
    {"XPPen", "https://www.xp-pen.com/download/artist-10s.html", "https://www.xp-pen.com/download", "Artist10S", Product}, // 182
    {"XPPen", "https://www.xp-pen.com/download/artist-10-2nd-generation.html", "https://www.xp-pen.com/download", "CD100FH_PK", Product}, // 183
    {"XPPen", "https://www.xp-pen.com/download/artist-10-2nd-generation.html", "https://www.xp-pen.com/download", "CD100FH_G", Product}, // 184
    {"XPPen", "https://www.xp-pen.com/download/artist-10-2nd-generation.html", "https://www.xp-pen.com/download", "CD100FH_BE", Product}, // 185
    {"XPPen", "https://www.xp-pen.com/download/artist-10-2nd-generation.html", "https://www.xp-pen.com/download", "CD100FH_BK", Product}, // 186
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "LPH2412U-A", Centre}, // 187
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "LPH1612U-A", Centre}, // 188
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTC133-W0A", Centre}, // 189
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTH271", Centre}, // 190
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTH-2420", Centre}, // 191
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTK-2420", Centre}, // 192
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTH167", Centre}, // 193
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTK-2260/K0", Centre}, // 194
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "RDS-220", Centre}, // 195
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "RDS-160", Centre}, // 196
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT2401", Centre}, // 197
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-240", Centre}, // 198
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-221V2", Centre}, // 199
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-192", Centre}, // 200
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT1561", Centre}, // 201
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-156 Pro", Centre}, // 202
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT1302", Centre}, // 203
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-133", Centre}, // 204
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-221 Pro", Centre}, // 205
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-191V2", Centre}, // 206
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS2402", Centre}, // 207
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS2202", Centre}, // 208
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTHA140", Support}, // 209
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTHA116C", Support}, // 210
    {"XPPen", "https://www.xp-pen.com/download/magic-note-pad.html", "https://www.xp-pen.com/download", "MNP1095", Support}, // 211
    {"XPPen", "https://www.xp-pen.com/download/magic-drawing-pad.html", "https://www.xp-pen.com/download", "9494G", Support}, // 212
    {"ugee", "https://www.ugee.com/drawing-pad/ut3", "https://www.ugee.com/download", "UT3", Support}, // 213
    {"TCL", "https://www.tcl.com/global/en/support-mobile/model/tcl-nxtpaper-14", "https://www.tcl.com/global/en/support-mobile/model/tcl-nxtpaper-14", "9491G", Support}, // 214
    {"TCL", "https://www.tcl.com/global/en/support-mobile/model/tcl-tab-10-gen-2", "https://www.tcl.com/global/en/support-mobile/model/tcl-tab-10-gen-2", "8496G", Support}, // 215
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "KS2401", Centre}, // 216
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "KS1601", Centre}, // 217
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS2201", Centre}, // 218
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS1901", Centre}, // 219
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS1563", Centre}, // 220
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS1562", Centre}, // 221
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GS1331", Centre}, // 222
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT185", Centre}, // 223
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-220 v2", Centre}, // 224
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-156 V2", Centre}, // 225
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-156", Centre}, // 226
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "X7", Support}, // 227
    {"BOSTO", "https://www.bostotablet.com/driver/", "https://www.bostotablet.com/driver/", "BT-101C", Centre}, // 228
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "GT-191", Centre}, // 229
    {"Wacom", "https://developer-support.wacom.com/hc/en-us/articles/9354527258007-STU-Driver-Installation", "https://www.wacom.com/en-us/support/product-support/Drivers", "STU-500", Support}, // 230
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "DTU-1031X", Centre}, // 231
    {"DigiDraw", "https://www.digidraw.com/Download/K30", "https://www.digidraw.com/Download/index.aspx", "K30", Product}, // 232
    {"Huion", "https://www.huion.com/download", "https://www.huion.com/download", "K20", Centre}, // 233
    {"Wacom", "https://www.wacom.com/en-us/support/product-support/Drivers", "https://www.wacom.com/en-us/support/product-support/Drivers", "ACK411050", Centre}, // 234
    {"TourBox", "https://tourboxtech.com/en/downloads/windows/", "https://tourboxtech.com/en/downloads/windows/", "TourBoxNeo", Centre}, // 235
    {"XPPen", "https://www.xp-pen.com/download/pilot-pro.html", "https://www.xp-pen.com/download", "ACC02-A", Product}, // 236
    {"Xencelabs", "https://www.xencelabs.com/support/download-drivers/", "https://www.xencelabs.com/support/download-drivers/", "QuickKeys", Centre}, // 237
};
static_assert(std::size(book)==std::size(penlab18::devices),"Review URLs if the catalog changes");
inline const Route *get(int id){return id>=0 && id<int(std::size(book))? &book[id]:nullptr;}
inline bool allowed(const S &value){
    if(value.isEmpty()||!value.startsWith("https://"))return false;
    for(const auto &r:book)if(value==r.url || value==r.centre)return true;
    return false;
}
inline S caption(Page kind){
    return kind==Product?L("Driver page","تعريف الموديل"):
           kind==Centre?L("Driver downloads","مركز التعريفات"):L("Product support","دعم المنتج");
}
}
