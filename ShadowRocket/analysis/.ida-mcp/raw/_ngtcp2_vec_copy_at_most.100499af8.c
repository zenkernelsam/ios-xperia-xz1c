// _ngtcp2_vec_copy_at_most @ 0x100499af8
unsigned __int64 __fastcall ngtcp2_vec_copy_at_most(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        unsigned __int64 a5)
{
  unsigned __int64 result; // x0
  unsigned __int64 v7; // x9
  __int64 i; // x10
  unsigned __int64 v9; // x12
  __int64 v10; // x11
  bool v11; // cf

  result = 0;
  if ( a5 && a4 && a2 )
  {
    result = 0;
    v7 = 0;
    while ( 1 )
    {
      for ( i = a3 + 16 * v7; ; i += 16 )
      {
        v9 = *(_QWORD *)(i + 8);
        if ( v9 )
          break;
        if ( ++v7 >= a4 )
          return result;
      }
      v10 = a1 + 16 * result;
      if ( v9 > a5 )
        break;
      *(_OWORD *)v10 = *(_OWORD *)i;
      a5 -= *(_QWORD *)(v10 + 8);
      ++v7;
      ++result;
      if ( a5 )
        v11 = v7 >= a4;
      else
        v11 = 1;
      if ( v11 || result >= a2 )
        return result;
    }
    *(_QWORD *)v10 = *(_QWORD *)i;
    *(_QWORD *)(v10 + 8) = a5;
    ++result;
  }
  return result;
}
