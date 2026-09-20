// _aca_crypto_encrypt @ 0x10049dcb4
__int64 __fastcall aca_crypto_encrypt(__int64 a1, __int64 *a2, __int64 a3, size_t a4, char *a5, _QWORD *a6)
{
  __int64 v8; // x0
  __int64 v13; // x20

  v8 = *a2;
  if ( *a2 )
  {
    if ( *((_BYTE *)a2 + 8) )
    {
      sub_100267470(v8, a5, a6, a3, a4);
      return 1;
    }
    else
    {
      v13 = 1;
      *((_BYTE *)a2 + 8) = 1;
      sub_1002660C0(v8, 0, 0, a1 + 10, (char *)a2 + 12, 1);
      sub_100267470(*a2, a5, a6, a3, a4);
      memmove(&a5[*((unsigned __int16 *)a2 + 5)], a5, a4);
      memcpy(a5, (char *)a2 + 12, *((unsigned __int16 *)a2 + 5));
      *a6 += *((unsigned __int16 *)a2 + 5);
    }
  }
  else
  {
    v13 = 0;
    *a6 = 0;
  }
  return v13;
}
