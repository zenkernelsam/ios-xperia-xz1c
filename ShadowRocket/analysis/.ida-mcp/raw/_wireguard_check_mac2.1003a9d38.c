// _wireguard_check_mac2 @ 0x1003a9d38
bool __fastcall wireguard_check_mac2(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6)
{
  _BYTE v10[16]; // [xsp+8h] [xbp-48h] BYREF
  _BYTE v11[16]; // [xsp+18h] [xbp-38h] BYREF

  sub_1003A9DDC(a1, v11, a4, a5);
  blake2s(v10, 16, v11, 16, a2, a3);
  return (unsigned int)sub_1002DC18C(v10, a6, 16) == 0;
}
