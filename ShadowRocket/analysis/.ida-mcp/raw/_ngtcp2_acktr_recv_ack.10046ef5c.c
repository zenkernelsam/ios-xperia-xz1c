// _ngtcp2_acktr_recv_ack @ 0x10046ef5c
__int64 __fastcall ngtcp2_acktr_recv_ack(__int64 result, _QWORD *a2)
{
  __int64 v3; // x19
  __int64 v4; // x23
  unsigned __int64 v5; // x22
  unsigned __int64 v6; // x21
  __int64 v7; // x8
  __int64 v8; // x23
  _QWORD *v9; // x9
  __int64 v10; // x25
  __int64 v11; // x26
  __int64 v12; // x9

  v3 = result;
  v4 = a2[1];
  v5 = *(_QWORD *)(result + 40);
  if ( v5 )
  {
    v6 = 0;
    while ( 1 )
    {
      result = ngtcp2_ringbuf_get(v3, v6);
      if ( v4 >= *(_QWORD *)(result + 8) )
        break;
      if ( v5 == ++v6 )
        return result;
    }
  }
  else
  {
    v6 = 0;
  }
  if ( v6 != v5 )
  {
    v7 = v4 - a2[7];
    if ( v7 > *(_QWORD *)(result + 8) )
    {
      if ( !a2[8] || v6 >= v5 )
        return result;
      v8 = 0;
      while ( 1 )
      {
        v9 = (_QWORD *)(a2[9] + 16 * v8);
        v10 = v9[1];
        v11 = v7 - *v9 - 2;
        while ( 1 )
        {
          v12 = *(_QWORD *)(result + 8);
          if ( v12 <= v11 )
            break;
          if ( v5 - 1 == v6 )
            return result;
          result = ngtcp2_ringbuf_get(v3, ++v6);
        }
        v7 = v11 - v10;
        if ( v12 >= v11 - v10 )
          break;
        if ( (unsigned __int64)++v8 >= a2[8] || v6 >= v5 )
          return result;
      }
    }
    return sub_10046F088(v3, v3, v6);
  }
  return result;
}
