// _jv_dump_string @ 0x1003ce8b4
__int64 __fastcall jv_dump_string(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x1
  void *v7; // x0
  _QWORD v9[2]; // [xsp+0h] [xbp-30h] BYREF

  v9[0] = jv_string("");
  v9[1] = v6;
  v7 = tsd_dtoa_context_get();
  sub_1003CDFD4(v7, a1, a2, a3, 0, 0, v9);
  return v9[0];
}
