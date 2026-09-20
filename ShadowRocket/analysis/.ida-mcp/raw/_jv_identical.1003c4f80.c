// _jv_identical @ 0x1003c4f80
bool __fastcall jv_identical(unsigned __int64 a1, _QWORD *a2, __int64 a3, _QWORD *a4)
{
  unsigned __int8 v5; // w20
  _BOOL8 v8; // x21

  v5 = a3;
  v8 = (unsigned __int8)a1 == (unsigned __int8)a3 && a2 == a4 && (a3 ^ a1) < 0x10000;
  jv_free(a1, a2);
  jv_free(v5, a4);
  return v8;
}
