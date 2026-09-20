// _jv_dump @ 0x1003ce860
__int64 __fastcall jv_dump(__int64 a1, __int64 a2, __int64 a3)
{
  FILE *v6; // x22
  void *v7; // x0

  v6 = __stdoutp;
  v7 = tsd_dtoa_context_get();
  return sub_1003CDFD4(v7, a1, a2, a3, 0, v6, 0);
}
