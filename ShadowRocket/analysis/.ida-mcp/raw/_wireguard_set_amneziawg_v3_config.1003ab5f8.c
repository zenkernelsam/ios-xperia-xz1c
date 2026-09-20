// _wireguard_set_amneziawg_v3_config @ 0x1003ab5f8
__int64 __fastcall wireguard_set_amneziawg_v3_config(__int64 result, __int128 *a2)
{
  __int128 v2; // q0
  __int128 v3; // q1
  __int128 v4; // q2
  __int64 v5; // x9
  __int64 v6; // x9
  __int64 v7; // x9
  __int64 v8; // x9
  __int64 v9; // x9

  if ( result && a2 )
  {
    v2 = *a2;
    v3 = a2[1];
    v4 = a2[2];
    *(_OWORD *)(result + 264) = a2[3];
    *(_OWORD *)(result + 248) = v4;
    *(_OWORD *)(result + 232) = v3;
    *(_OWORD *)(result + 216) = v2;
    *(_DWORD *)(result + 280) = 500;
    v5 = *(_QWORD *)((char *)a2 + 20);
    if ( HIDWORD(v5) < (unsigned int)v5 )
      v5 = 0;
    *(_QWORD *)(result + 236) = v5;
    v6 = *(_QWORD *)((char *)a2 + 28);
    if ( HIDWORD(v6) < (unsigned int)v6 )
      v6 = 0;
    *(_QWORD *)(result + 244) = v6;
    v7 = *(_QWORD *)((char *)a2 + 36);
    if ( HIDWORD(v7) < (unsigned int)v7 )
      v7 = 0;
    *(_QWORD *)(result + 252) = v7;
    v8 = *(_QWORD *)((char *)a2 + 44);
    if ( HIDWORD(v8) < (unsigned int)v8 )
      v8 = 0;
    *(_QWORD *)(result + 260) = v8;
    v9 = *(_QWORD *)((char *)a2 + 52);
    if ( HIDWORD(v9) < (unsigned int)v9 )
      v9 = 0;
    *(_QWORD *)(result + 268) = v9;
    *(_BYTE *)(result + 212) = 1;
  }
  return result;
}
