// _aca_crypto_init @ 0x10049dc2c
void __fastcall aca_crypto_init(__int64 a1, __int64 *a2, __int64 a3)
{
  __int64 v6; // x0

  *(_OWORD *)a2 = 0u;
  *((_OWORD *)a2 + 1) = 0u;
  v6 = sub_100265F9C(a1);
  *a2 = v6;
  sub_1002660C0(v6, *(_QWORD *)a1, 0, 0, 0, a3);
  sub_1002675F4(*a2, *(unsigned __int16 *)(a1 + 8));
  sub_1002675A8(*a2, 1);
  if ( (_DWORD)a3 )
    arc4random_buf((char *)a2 + 12, 0x10u);
}
