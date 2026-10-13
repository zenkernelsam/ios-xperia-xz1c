Утилита предназначена для получения информации о флеше примененном в nvme ssd на контроллере Phison PS5007/5008/5012/5013/5015/5017/5016/5018/5019/5021/5025/5026/5027/5031 и HG2283.
Так же работает с PS5007/5008/5013/5019/5021/5027/5031, HG2283 в rom mode.
Phison PS5008+ - только разблокированные (kingston a1000, ранние модели на 5012), для заблокированных только часть инроформации.

Для работы необходимы определенные версии драйверов. Полная поддержка:
intel nvme 3.2, 4.0
samsung 1.4,2.3,3.0
plextor 1.4
realtek 1.4
ofa nvme 1.2-1.5
phison 1.0e (требует отключения проверки цифровой подписи)
phison 1.2

Так же возможно подключение через usb-pcie/nvme мост JMS583 (проверено с fw.205, для более старых возможно потребуется обновление),
ASM2362/4 (для 2362 нужна прошивка 19xxxx, для 2364 - от внешнего seagate firecuda) и RTL9210[B] (нужна прошивка 1.27 или выше).

Частичная поддержка (полностью - PS5007, частично - PS5012, не поддерживается PS5007/PS5008 в rom mode):
stornvme от Windows 10 (Standard NVM Express Controller)

Не поддерживаются (и не будут):
microsoft stornvme от w7,w8

При необходимости совместимый драйвер можно временно принудительно поставить (причем на дисковый контроллер, а не сам диск) других производителей, он возможны и несовместимости.

Запускать с параметром - номером диска, например:
phison_e7_flash_id 0
phison_e7_flash_id 1y - для отключения "press any key" перед завершением

Если запустить без параметра - будет выведен список дисков и запрос.
---
Phison E7 SSD flash id v0.02a by Ochkin Vadim
OS: 6.2 build 9200
 0: (SSD Smartbuy 120GB
 1: (OCZ-VERTEX4
 2: NVMe    Force MP500
Please select drive number:
---

Отчет выводится на экран и сохраняется в файл phison_e7_flash_id.txt, который перезаписывается.
Так же сохраняется файл phison_e7_flash_id_smart.txt, в котором как стандартный nvme smart, так и расширенный для поддерживаемых моделей.
Так же сохраняется:
phison_e7_flash_id_smart.txt	- стандартный nvme smart и расширенный для поддерживаемых моделей.
phison_e7_flash_id_ppg.txt	- декодированный nand parameter page (если есть)

О базовых проблемах совместимости.
Большинство накопителей на E8/E12 (а так же E7/E8 в rom mode) не поддерживалю CEL. Это не позволяет пропускать vendor-specific команды через драйвер stornvme от w10.

Замечения по PS5008:
Получить список FID'ов для заблокированных накопителей возможно в rom mode.
При этом есть ограничения на поддерживаемые драйвера - stornvme от windows 10 не поддерживается.
Для временного перехода в rom mode нужно перед подачей питания замкнуть пару контактных отверстий, обычно расположенных с краю накопителя около фиксирующего винта, перед подачей питания. После включения убрать.
Далее после загрузки системы надо принудительно установить любой драйвер из списка поддерживаемых и при необходимости перезагрузится (не отключая питания!).
Данные на диске в этом режиме будут недоступны, но с ними ничего не случится.
После снятия питания диск перейдет в обычный режим.

Примеры отчетов:

E7:
---
v0.08a
OS: 5.1 build 2600 Service Pack 3
Drive   : 12(USB)
Model   : Force MP500                             
Fw      : E7FM05.0
Size    : 114473 MB
LBA Size: 512
Controller    : PS5007-E7
P/N     : 511-170124373   
F/W     : E7SM04.1
VID:SSVID:DID: 0x1987:0x1987:0x5007
Ch0CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch2CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch4CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch6CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch1CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch3CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch5CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Ch7CE0: 0x98,0x3a,0xa4,0x93,0x7a,0x51,0x8,0x4 - Toshiba 15nm MLC 16k 128Gb/CE 128Gb/die 4Plane/die
Flash CE      : 8
Flash Channel : 8
Interleave    : 1
Block per CE  : 4252
DRAM Size     : 268435456

Defects Early RDT Prefmt Runtime
Ch0CE0:  54   0   0   0
Ch1CE0:  27   0   0   0
Ch2CE0:  27   0   0   0
Ch3CE0:  72   0   0   0
Ch4CE0:  44   0   0   0
Ch5CE0:  21   0   0   0
Ch6CE0:  84   0   0   0
Ch7CE0:  66   0   0   0
Total : 395   0   0   0

Early defect list
Ch0CE0: 168 169 184 185 232 233 351 445 455 788 862 901 993 1009 1069 1293 1394 1441 1469 1569 1672 1760 1761 1801 1924 1925 2065 2137 2282 2293 2339 2384 2393 2621 2772 2796 2833 2892 2936 3004 3041 3128 3217 3347 3350 3406 3522 3628 3644 3760 4024 4030 4120 4183
Ch1CE0: 168 169 232 233 436 1111 1316 1417 1423 1472 1647 1670 1694 1819 2670 2781 2840 3244 3281 3316 3548 3697 3909 4022 4064 4174 4200
Ch2CE0: 168 169 184 185 232 233 262 422 472 606 819 1227 1337 1357 1653 2129 2489 2676 2873 2920 2940 3525 3555 3812 3816 3827 4149
Ch3CE0: 168 169 232 233 256 271 278 316 323 335 340 359 553 658 741 751 765 801 966 982 993 1245 1357 1433 1516 1576 1613 1726 1790 1905 1929 1953 2074 2159 2279 2350 2379 2559 2583 2693 2711 2718 2743 2848 2858 2892 3177 3192 3269 3289 3325 3335 3379 3380 3419 3528 3541 3616 3632 3665 3676 3702 3720 3721 3817 3852 3858 3925 4033 4059 4191 4219
Ch4CE0: 168 169 232 233 567 736 737 757 803 996 1010 1160 1291 1305 1428 1661 1817 2140 2143 2186 2255 2411 2479 2518 2567 2708 2715 2741 2877 2909 2946 3033 3327 3468 3594 3609 3694 3774 3908 3926 4087 4161 4163 4195
Ch5CE0: 46 168 169 176 177 232 233 1632 1960 2134 2186 2472 2642 2764 2870 2915 3148 3597 3894 3897 4215
Ch6CE0: 36 103 127 168 169 175 232 233 257 295 437 450 532 571 623 692 763 862 911 915 946 970 975 983 1010 1159 1267 1302 1303 1318 1354 1478 1655 1687 1790 1828 1934 2142 2159 2314 2382 2402 2430 2436 2596 2635 2651 2720 2748 2759 2765 2777 2795 2927 2946 3055 3179 3193 3194 3231 3262 3276 3383 3423 3432 3474 3494 3522 3526 3558 3562 3612 3639 3691 3719 3774 3798 3899 3964 3975 4021 4081 4150 4217
Ch7CE0: 23 38 168 169 232 233 260 328 365 686 744 750 872 902 925 989 1307 1463 1471 1502 1569 1590 1617 1662 1674 1685 1754 1899 1917 1933 2081 2099 2171 2180 2348 2422 2423 2426 2455 2474 2522 2653 2770 2939 2953 2973 2984 3043 3054 3082 3223 3308 3386 3533 3557 3620 3726 3782 3955 3979 4049 4115 4123 4167 4230 4245

Later Runtime list
---

E8/locked:
---
v0.1a
OS: 10.0 build 15063 
Drive     : 4(NVME)
Scsi      : 3
Driver    : OFA
Model     : m.2 Smartbuy PS5008-2280T 240GB         
Fw        : E8FM11.5
Size      : 228936 MB
LBA Size  : 512
Firmware lock supported [02 01] [P001] [0100] - Drive locked
Controller: PS5008-E8
Nand vendor   : Toshiba (0x98)
CPU Clk       : 400
Flash CE      : 8
Flash Channel : 4
Interleave    : 2
Flash CE Mask : [++------ ++------ ++------ ++------]
Flash Clk,MT  : 534
Block per CE  : 2956
Page per Block: 768
Bit Per Cell  : 3(TLC)
DRAM Size,MB  : 256
DRAM Clock,MHz: 400
---

E8/rom mode:
---
v0.01a
OS: 6.2 build 9200 
Drive : 2
Scsi  : 1
Driver: OFA
Model : PS5008(E8)                              
Fw    : E8RM01.0
Controller: PS5008-E8 in Rom Mode
Bank00: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank01: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank08: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank09: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank16: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank17: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank24: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank25: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
---

E12:
---
v0.14a
OS: 5.1 build 2600 Service Pack 3
Drive     : 15(USB)
Model     : PNY CS3030 250GB SSD                    
Fw        : CS303121
Size      : 238475 MB
LBA Size  : 512
AdminCmd  : 0x02 0x03 0x0E 0x0F 0x10 0x11 0x16 0x17 0x18 0x19 0x1C 0x1D 0x20 0x21 0x22 0x23 0x24 0x25 0x26 0x27 0x28 0x29 0x30 0x31 0x32 0x33 0x34 0x35 0x3C 0x3D 0x40 0x41 0x42 0x43 0x44 0x45 0x48 0x49 0x4C 0x4D 0x52 0x53 0x56 0x57 0x5A 0x5B 0x5C 0x5D 0x5E 0x5F 0x68 0x69 0x6C 0x6D 0x72 0x73 0x78 0x79 0x7A 0x7B 0x7C 0x7D 0x7E 0x7F 0x80 0x81 0x82 0x83 0x84 0x85 0x86 0x87 0x8C 0x8D 0x8E 0x8F 0x92 0x93 0x98 0x99 0x9A 0x9B 0x9E 0x9F 0xA4 0xA5 0xA8 0xA9 0xB2 0xB3 0xB8 0xB9 0xBC 0xBD 0xBE 0xBF 0xC8 0xC9 0xCA 0xCB 0xD2 0xD3 0xD4 0xD5 0xD6 0xD7 0xDA 0xDB 0xDC 0xDD 0xE0 0xE1 0xE2 0xE3 0xE8 0xE9 0xF4 0xF5 0xF6 0xF7 0xF8 0xF9 0xFA 0xFB 0xFC 0xFD
I/O Cmd   : 0x02 0x03 0x04 0x05 0x06 0x07 0x08 0x09 0x0A 0x0B 0x0C 0x0D 0x0E 0x0F 0x16 0x17 0x18 0x19 0x1A 0x1B 0x1E 0x1F 0x22 0x23 0x28 0x29 0x30 0x31 0x32 0x33 0x34 0x35 0x38 0x39 0x3A 0x3B 0x3C 0x3D 0x3E 0x3F 0x48 0x49 0x4E 0x4F 0x54 0x55 0x58 0x59 0x5A 0x5B 0x66 0x67 0x68 0x69 0x6C 0x6D 0x76 0x77 0x78 0x79 0x7A 0x7B 0x7E 0x7F 0x80 0x81 0x82 0x83 0x84 0x85 0x86 0x87 0x88 0x89 0x8E 0x8F 0x94 0x95 0x98 0x99 0x9A 0x9B 0xA2 0xA3 0xA8 0xA9 0xAA 0xAB 0xAC 0xAD 0xB0 0xB1 0xB4 0xB5 0xB6 0xB7 0xBA 0xBB 0xBC 0xBD 0xBE 0xBF 0xC2 0xC3 0xC8 0xC9 0xCA 0xCB 0xCC 0xCD 0xD6 0xD7 0xD8 0xD9 0xDA 0xDB 0xDC 0xDD 0xDE 0xDF 0xE2 0xE3 0xE4 0xE5 0xE6 0xE7 0xE8 0xE9 0xEA 0xEB 0xEC 0xED 0xEE 0xEF 0xF0 0xF1 0xF6 0xF7 0xF8 0xF9 0xFA 0xFB
Controller: PS5012-E12
F/W       : ECFM12.1 00
P/N       : 511-190220353   
Bank00: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank01: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank02: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank03: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank04: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank05: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank06: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank07: 0x98,0x3c,0x98,0xb3,0x76,0x72,0x8,0xe - Toshiba 64L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
CPU Clk       : 666
Flash CE      : 8
Flash Channel : 8
Interleave    : 1
Flash CE Mask : [++++++++ -------- -------- --------]
FlashR Clk,MT : 533
FlashW Clk,MT : 533
Block per CE  : 2956
Page per Block: 768
Bit Per Cell  : 3(TLC)
DRAM Size,MB  : 128
DRAM Clock,MHz: 1600
DRAM Type     : DDR3
PMIC Type     : PS6102/PS6106
PE Cycle Limit: 3000
ParPage   : 00

Defects Early Read Prog Erase
Bank00:   13    0    0    0
Bank01:   20    0    0    0
Bank02:   12    0    0    0
Bank03:   16    0    0    0
Bank04:    7    0    0    0
Bank05:    4    0    0    0
Bank06:   12    0    0    0
Bank07:   23    0    0    0
Total :  107    0    0    0

Defects Early Read Prog Erase
Ce00Pl0:    5    0    0    0
Ce00Pl1:    8    0    0    0
Ce01Pl0:    7    0    0    0
Ce01Pl1:   13    0    0    0
Ce02Pl0:    7    0    0    0
Ce02Pl1:    5    0    0    0
Ce03Pl0:    7    0    0    0
Ce03Pl1:    9    0    0    0
Ce04Pl0:    4    0    0    0
Ce04Pl1:    3    0    0    0
Ce05Pl0:    0    0    0    0
Ce05Pl1:    4    0    0    0
Ce06Pl0:    5    0    0    0
Ce06Pl1:    7    0    0    0
Ce07Pl0:   10    0    0    0
Ce07Pl1:   13    0    0    0
Total  :  107    0    0    0
---

E12/stornvme:
---
v0.1a
OS: 10.0 build 15063 
Drive     : 2(NVME)
Scsi      : 1
Driver    : W10
Model     : PNY CS3030 250GB SSD                    
Fw        : CS303121
Size      : 238475 MB
LBA Size  : 512
Controller: PS5012-E12
P/N       : 511-190220353   
CPU Clk       : 666
Flash CE      : 8
Flash Channel : 8
Interleave    : 1
Flash CE Mask : [++++++++ -------- -------- --------]
FlashR Clk,MT : 533
FlashW Clk,MT : 533
Block per CE  : 2956
Page per Block: 768
Bit Per Cell  : 3(TLC)
DRAM Size,MB  : 128
DRAM Clock,MHz: 1600
DRAM Type     : DDR3
---

E13:
---
v0.1a
OS: 10.0 build 15063 
Drive     : 6(USB)
Model     : m.2 Smartbuy PS5013T-2280T 256GB        
Fw        : EDFM00E2
Size      : 244198 MB
LBA Size  : 512
AdminCmd  : 0x00 0x01 0x02 0x04 0x05 0x06 0x08 0x09 0x0A 0x0C 0x0D 0x10 0x11 0x14 0x15 0x18 0x80 0x81 0x82 0x84 0xD0 0xD1 0xD2 0xF4
I/O Cmd   : 0x00 0x01 0x02 0x04 0x08 0x09
Firmware lock supported [02 03] [P001] [0100]
Controller: PS5013-E13
P/N       : 511-190826186   
Bank00: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank01: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank02: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank03: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank04: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank05: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank06: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank07: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
CPU Clk       : 667
Flash CE      : 8
Flash Channel : 4
Interleave    : 2
Flash CE Mask : [++++++++ -------- -------- --------]
Flash Clk,MT  : 533
Block per CE  : 1980
Page per Block: 1152
Bit Per Cell  : 3(TLC)
PMIC Type     : PS6103

Defects Early Read Prog Erase
Bank00:   10    0    0    0
Bank01:   33    0    0    0
Bank02:   29    0    0    0
Bank03:   15    0    0    0
Bank04:    7    1    0    0
Bank05:    6    1    0    0
Bank06:    3    1    0    0
Bank07:   12    0    0    0
Total :  115    3    0    0

Defects Early Read Prog Erase
Ce00Pl0:    5    0    0    0
Ce00Pl1:    5    0    0    0
Ce01Pl0:   23    0    0    0
Ce01Pl1:   10    0    0    0
Ce02Pl0:    5    0    0    0
Ce02Pl1:   24    0    0    0
Ce03Pl0:    9    0    0    0
Ce03Pl1:    6    0    0    0
Ce04Pl0:    1    1    0    0
Ce04Pl1:    6    0    0    0
Ce05Pl0:    1    0    0    0
Ce05Pl1:    5    1    0    0
Ce06Pl0:    0    0    0    0
Ce06Pl1:    3    1    0    0
Ce07Pl0:    8    0    0    0
Ce07Pl1:    4    0    0    0
Total  :  115    3    0    0
---

E13/rom:
---
v0.08-test4
OS: 6.2 build 9200 
Drive     : 6(USB)
Model     : PCIe SSD                                
Fw        : EDRM01.0
S/N       : AL4RHNODU8I9DLB9MN8Z
Size      : 1 MB
LBA Size  : 512
Controller: PS5013-E13 in Rom Mode
Bank00: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank01: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank03: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank05: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank07: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank08: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank09: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank11: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank13: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank15: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank16: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank17: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank19: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank21: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank23: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank24: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank25: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank27: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank29: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
Bank31: 0x98,0x3c,0x98,0xb3,0x76,0xe3,0x8,0x1e - Toshiba 96L BiCS TLC 16k 256Gb/CE 256Gb/die 2Plane/die
List of banks possible incorrect
---
