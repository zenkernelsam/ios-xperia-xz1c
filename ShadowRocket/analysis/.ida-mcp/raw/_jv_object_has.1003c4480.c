// _jv_object_has @ 0x1003c4480
bool __fastcall jv_object_has(__int64 a1, _QWORD *a2, unsigned __int8 a3, _QWORD *a4)
{
  unsigned __int8 v7; // w22
  _BOOL8 v8; // x23

  if ( (a1 & 0xF) != 7 )
    sub_100523C6C();
  if ( (a3 & 0xF) != 5 )
    sub_100523C94();
  v7 = a1;
  v8 = sub_1003C4418(a1, a2) != 0;
  jv_free(v7, a2);
  jv_free(a3, a4);
  return v8;
}
