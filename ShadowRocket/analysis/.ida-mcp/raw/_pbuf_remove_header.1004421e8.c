// _pbuf_remove_header @ 0x1004421e8
__int64 __fastcall pbuf_remove_header(__int64 a1, unsigned __int64 a2)
{
  __int64 result; // x0
  unsigned __int64 v4; // x9

  result = 1;
  if ( a1 && !(a2 >> 16) )
  {
    if ( a2 )
    {
      v4 = *(unsigned __int16 *)(a1 + 18);
      if ( v4 >= a2 )
      {
        result = 0;
        *(_QWORD *)(a1 + 8) += a2;
        *(_WORD *)(a1 + 18) = v4 - a2;
        *(_WORD *)(a1 + 16) -= a2;
      }
    }
    else
    {
      return 0;
    }
  }
  return result;
}
