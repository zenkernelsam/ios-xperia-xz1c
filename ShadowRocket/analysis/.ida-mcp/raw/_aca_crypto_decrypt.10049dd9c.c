// _aca_crypto_decrypt @ 0x10049dd9c
__int64 __fastcall aca_crypto_decrypt(__int64 a1, _QWORD *a2, __int64 a3, __int64 a4, __int64 a5, _QWORD *a6)
{
  *a6 = 0;
  if ( !*a2 )
    return 0;
  if ( !*((_BYTE *)a2 + 8) )
  {
    sub_1002660C0(*a2, 0, 0, a1 + 10, "", 0);
    *((_BYTE *)a2 + 8) = 1;
  }
  if ( a4 )
    sub_100267470(*a2, a5, a6, a3, a4);
  return 1;
}
