// _control_generate_keypair @ 0x10039939c
__int64 __fastcall control_generate_keypair(_BYTE *a1, __int64 a2)
{
  sub_1002E7330(a1, 32);
  *a1 &= 0xF8u;
  a1[31] = a1[31] & 0x3F | 0x40;
  return sub_1002B8824(a2, a1, &unk_10060ACF8);
}
