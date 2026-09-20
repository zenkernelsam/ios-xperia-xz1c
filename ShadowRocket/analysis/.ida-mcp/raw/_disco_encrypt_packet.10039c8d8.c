// _disco_encrypt_packet @ 0x10039c8d8
unsigned __int64 __fastcall disco_encrypt_packet(
        __int64 a1,
        unsigned __int64 a2,
        char *a3,
        unsigned __int64 a4,
        __int64 a5,
        __int128 *a6)
{
  unsigned __int64 v6; // x19
  __int128 v11; // q0
  __int128 v13; // [xsp+0h] [xbp-50h] BYREF
  __int64 v14; // [xsp+10h] [xbp-40h]

  v6 = a4 + 78;
  if ( a4 + 78 > a2 )
    return 0;
  *(_WORD *)(a1 + 4) = -21358;
  *(_DWORD *)a1 = -1611639980;
  v11 = *a6;
  *(_OWORD *)(a1 + 22) = a6[1];
  *(_OWORD *)(a1 + 6) = v11;
  sub_1002E7330(&v13, 24);
  *(_OWORD *)(a1 + 38) = v13;
  *(_QWORD *)(a1 + 54) = v14;
  wireguard_xsalsa20poly1305_encrypt(a1 + 62, a3, a4, (__int64)&v13, a5);
  return v6;
}
