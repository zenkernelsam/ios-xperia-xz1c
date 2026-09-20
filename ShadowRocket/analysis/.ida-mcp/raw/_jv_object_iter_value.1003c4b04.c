// _jv_object_iter_value @ 0x1003c4b04
__int64 __fastcall jv_object_iter_value(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  __int64 result; // x0

  v3 = sub_1003C4D5C(a1, a2, a3);
  result = *(_QWORD *)(v3 + 24);
  if ( (result & 0x80) != 0 )
    ++**(_DWORD **)(v3 + 32);
  return result;
}
