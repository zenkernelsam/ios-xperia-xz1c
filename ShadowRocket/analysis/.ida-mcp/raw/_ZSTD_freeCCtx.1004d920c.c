// _ZSTD_freeCCtx @ 0x1004d920c
unsigned __int64 __fastcall ZSTD_freeCCtx(unsigned __int64 result)
{
  _QWORD *v1; // x19
  unsigned __int64 v2; // x20
  void (__fastcall *v3)(_QWORD, _QWORD *); // x8

  if ( result )
  {
    v1 = (_QWORD *)result;
    if ( *(_QWORD *)(result + 928) )
      return -64;
    if ( *(_QWORD *)(result + 704) <= result )
    {
      v2 = *(_QWORD *)(result + 712);
      sub_1004D928C(result);
      if ( v2 > (unsigned __int64)v1 )
        return 0;
    }
    else
    {
      sub_1004D928C(result);
    }
    v3 = (void (__fastcall *)(_QWORD, _QWORD *))v1[113];
    if ( v3 )
      v3(v1[114], v1);
    else
      free(v1);
    return 0;
  }
  return result;
}
