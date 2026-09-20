// _wireguard_check_mac1 @ 0x1003a9cb0
bool __fastcall wireguard_check_mac1(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  _BYTE v6[16]; // [xsp+8h] [xbp-28h] BYREF

  blake2s(v6, 16, a1 + 136, 32, a2, a3);
  return (unsigned int)sub_1002DC18C(v6, a4, 16) == 0;
}
