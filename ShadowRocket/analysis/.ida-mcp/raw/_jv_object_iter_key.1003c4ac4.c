// _jv_object_iter_key @ 0x1003c4ac4
__int64 __fastcall jv_object_iter_key(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  __int64 result; // x0

  v3 = sub_1003C4D5C(a1, a2, a3);
  result = *(_QWORD *)(v3 + 8);
  if ( (result & 0xF) != 5 )
    sub_100523EC4();
  if ( (result & 0x80) != 0 )
    ++**(_DWORD **)(v3 + 16);
  return result;
}
