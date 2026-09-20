// _ss_aes_128_cbc @ 0x10049b3e8
__int64 __fastcall ss_aes_128_cbc(__int64 a1, __int64 a2, __int64 a3)
{
  _BYTE v6[244]; // [xsp+4h] [xbp-12Ch] BYREF
  _QWORD v7[2]; // [xsp+F8h] [xbp-38h] BYREF

  v7[0] = 0;
  v7[1] = 0;
  sub_100294EE8(a3, 128, v6);
  sub_10025088C(a1, a2, 16, v6, v7, 1);
  return 0;
}
