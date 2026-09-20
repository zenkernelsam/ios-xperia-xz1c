// _wireguard_start_session @ 0x1003a9f7c size=0x250
__n128 __fastcall wireguard_start_session(__int64 a1, char a2)
{
  __int64 v4; // x0
  __int64 v5; // x8
  __int64 v6; // x10
  char v7; // w23
  char v8; // w22
  _OWORD *v9; // x8
  __int128 v10; // q1
  __int128 v11; // q1
  __int128 v12; // q0
  __int128 v13; // q0
  __int128 v14; // q1
  __int128 v15; // q1
  __int128 v16; // q0
  __int128 v17; // q0
  __n128 result; // q0
  __int128 v19; // q1
  __int128 v20; // q1
  __int128 v21; // q0
  __int128 v22; // q0
  __int128 v23; // [xsp+0h] [xbp-160h]
  __int128 v24; // [xsp+10h] [xbp-150h]
  __int128 v25; // [xsp+20h] [xbp-140h]
  __int128 v26; // [xsp+30h] [xbp-130h]
  __int128 v27; // [xsp+40h] [xbp-120h]
  __int128 v28; // [xsp+50h] [xbp-110h]
  __int128 v29; // [xsp+60h] [xbp-100h]
  _BYTE v30[30]; // [xsp+70h] [xbp-F0h]
  char v31; // [xsp+98h] [xbp-C8h] BYREF
  char v32; // [xsp+99h] [xbp-C7h]
  __int128 v33; // [xsp+9Ah] [xbp-C6h]
  __int128 v34; // [xsp+AAh] [xbp-B6h]
  __int128 v35; // [xsp+BAh] [xbp-A6h]
  __int128 v36; // [xsp+CAh] [xbp-96h]
  __int128 v37; // [xsp+DAh] [xbp-86h]
  __int128 v38; // [xsp+EAh] [xbp-76h]
  _BYTE v39[46]; // [xsp+FAh] [xbp-66h] BYREF

  v4 = sub_1002DC078(&v31, 144);
  v32 = a2;
  *(_QWORD *)&v39[38] = *(_QWORD *)(a1 + 856);
  *(_QWORD *)((char *)&v33 + 6) = wireguard_sys_now(v4);
  BYTE14(v35) = 1;
  BYTE14(v38) = 1;
  v5 = 64;
  if ( v32 )
    v6 = 16;
  else
    v6 = 64;
  if ( !v32 )
    v5 = 16;
  sub_1003AA1CC(&v31 + v6, &v31 + v5, a1 + 960, 0, 0);
  *(_QWORD *)&v39[30] = 0;
  memset(&v39[6], 0, 20);
  v31 = 1;
  sub_1002DC078(a1 + 864, 32);
  sub_1002DC078(a1 + 896, 32);
  sub_1002DC078(a1 + 928, 32);
  sub_1002DC078(a1 + 960, 32);
  *(_QWORD *)(a1 + 856) = 0;
  *(_BYTE *)(a1 + 852) = 0;
  v7 = v31;
  v8 = v32;
  v29 = *(_OWORD *)v39;
  *(_OWORD *)v30 = *(_OWORD *)&v39[16];
  *(_OWORD *)&v30[14] = *(_OWORD *)&v39[30];
  v25 = v35;
  v26 = v36;
  v27 = v37;
  v28 = v38;
  v23 = v33;
  v24 = v34;
  if ( (v32 & 1) != 0 )
  {
    v9 = (_OWORD *)(a1 + 552);
    if ( *(_BYTE *)(a1 + 696) == 1 )
    {
      v10 = *(_OWORD *)(a1 + 808);
      *(_OWORD *)(a1 + 648) = *(_OWORD *)(a1 + 792);
      *(_OWORD *)(a1 + 664) = v10;
      *(_OWORD *)(a1 + 680) = *(_OWORD *)(a1 + 824);
      v11 = *(_OWORD *)(a1 + 744);
      *(_OWORD *)(a1 + 584) = *(_OWORD *)(a1 + 728);
      *(_OWORD *)(a1 + 600) = v11;
      v12 = *(_OWORD *)(a1 + 776);
      *(_OWORD *)(a1 + 616) = *(_OWORD *)(a1 + 760);
      *(_OWORD *)(a1 + 632) = v12;
      v13 = *(_OWORD *)(a1 + 712);
      *v9 = *(_OWORD *)(a1 + 696);
      *(_OWORD *)(a1 + 568) = v13;
      sub_1002DC078(a1 + 696, 144);
      *(_BYTE *)(a1 + 696) = 0;
    }
    else
    {
      v19 = *(_OWORD *)(a1 + 520);
      *(_OWORD *)(a1 + 648) = *(_OWORD *)(a1 + 504);
      *(_OWORD *)(a1 + 664) = v19;
      *(_OWORD *)(a1 + 680) = *(_OWORD *)(a1 + 536);
      v20 = *(_OWORD *)(a1 + 456);
      *(_OWORD *)(a1 + 584) = *(_OWORD *)(a1 + 440);
      *(_OWORD *)(a1 + 600) = v20;
      v21 = *(_OWORD *)(a1 + 488);
      *(_OWORD *)(a1 + 616) = *(_OWORD *)(a1 + 472);
      *(_OWORD *)(a1 + 632) = v21;
      v22 = *(_OWORD *)(a1 + 424);
      *v9 = *(_OWORD *)(a1 + 408);
      *(_OWORD *)(a1 + 568) = v22;
    }
    *(_BYTE *)(a1 + 408) = v7;
    *(_BYTE *)(a1 + 409) = v8;
    *(_OWORD *)(a1 + 506) = v29;
    *(_OWORD *)(a1 + 522) = *(_OWORD *)v30;
    *(_OWORD *)(a1 + 536) = *(_OWORD *)&v30[14];
    *(_OWORD *)(a1 + 442) = v25;
    *(_OWORD *)(a1 + 458) = v26;
    *(_OWORD *)(a1 + 474) = v27;
    *(_OWORD *)(a1 + 490) = v28;
    *(_OWORD *)(a1 + 410) = v23;
    *(_OWORD *)(a1 + 426) = v24;
    return (__n128)v24;
  }
  else
  {
    *(_BYTE *)(a1 + 696) = v31;
    *(_BYTE *)(a1 + 697) = v8;
    v14 = *(_OWORD *)&v39[16];
    *(_OWORD *)(a1 + 794) = *(_OWORD *)v39;
    *(_OWORD *)(a1 + 810) = v14;
    *(_OWORD *)(a1 + 824) = *(_OWORD *)&v39[30];
    v15 = v36;
    *(_OWORD *)(a1 + 730) = v35;
    *(_OWORD *)(a1 + 746) = v15;
    v16 = v38;
    *(_OWORD *)(a1 + 762) = v37;
    *(_OWORD *)(a1 + 778) = v16;
    v17 = v34;
    *(_OWORD *)(a1 + 698) = v33;
    *(_OWORD *)(a1 + 714) = v17;
    sub_1002DC078(a1 + 552, 144);
    *(_BYTE *)(a1 + 552) = 0;
  }
  return result;
}