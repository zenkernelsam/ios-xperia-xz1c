// _block_append @ 0x1003b8884
_QWORD *__fastcall block_append(_QWORD *result, __int64 a2, __int64 a3)
{
  _QWORD *v3; // x8

  if ( a2 )
  {
    v3 = (_QWORD *)result[1];
    if ( v3 )
    {
      if ( *v3 )
        sub_1005227C0();
      if ( *(_QWORD *)(a2 + 8) )
        sub_1005227E8();
      *v3 = a2;
      *(_QWORD *)(a2 + 8) = v3;
    }
    else
    {
      *result = a2;
    }
    result[1] = a3;
  }
  return result;
}
