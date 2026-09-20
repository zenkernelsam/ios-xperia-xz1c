// _stack_push @ 0x1003bf498
__int64 __fastcall stack_push(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  _QWORD *v7; // x8

  if ( !(unsigned int)jv_get_kind(a2, a3) )
    sub_100522F18();
  result = sub_1003BF4F8(a1 + 56, *(unsigned int *)(a1 + 76), 16);
  *(_DWORD *)(a1 + 76) = result;
  v7 = (_QWORD *)(*(_QWORD *)(a1 + 56) + (int)result);
  *v7 = a2;
  v7[1] = a3;
  return result;
}
