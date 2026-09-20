// _ZSTD_freeCDict @ 0x1004db24c
__int64 __fastcall ZSTD_freeCDict(_QWORD *a1)
{
  __int64 v2; // x20
  _QWORD *v3; // x1
  bool v4; // w21
  void (__fastcall *v5)(__int64); // x22

  if ( a1 )
  {
    v2 = a1[757];
    v3 = (_QWORD *)a1[4];
    v4 = v3 > a1 || a1[5] <= (unsigned __int64)a1;
    v5 = (void (__fastcall *)(__int64))a1[756];
    a1[12] = 0;
    *((_OWORD *)a1 + 4) = 0u;
    *((_OWORD *)a1 + 5) = 0u;
    *((_OWORD *)a1 + 2) = 0u;
    *((_OWORD *)a1 + 3) = 0u;
    if ( v3 )
    {
      if ( !v5 )
      {
        free(v3);
        if ( !v4 )
          return 0;
        goto LABEL_12;
      }
      v5(v2);
    }
    if ( v4 )
    {
      if ( v5 )
      {
        ((void (__fastcall *)(__int64, _QWORD *))v5)(v2, a1);
        return 0;
      }
LABEL_12:
      free(a1);
    }
  }
  return 0;
}
