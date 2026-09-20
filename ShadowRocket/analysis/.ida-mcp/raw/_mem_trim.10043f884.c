// _mem_trim @ 0x10043f884
unsigned __int64 __fastcall mem_trim(unsigned __int64 result, unsigned int a2)
{
  unsigned int v2; // w11
  __int64 v4; // x8
  __int64 v6; // x12
  unsigned int v7; // w10
  unsigned int v8; // w13
  unsigned int *v9; // x14
  __int64 v10; // x11
  unsigned int *v11; // x13
  unsigned int v12; // w12

  if ( a2 + 7 >= 0x10 )
    v2 = (a2 + 7) & 0xFFFFFFF8;
  else
    v2 = 16;
  if ( v2 > 0x200000 || v2 < a2 )
    return 0;
  v4 = qword_100804538;
  if ( qword_100804538 <= result && qword_100804540 > result )
  {
    v6 = *(unsigned int *)(result - 16);
    v7 = result - 16 - qword_100804538;
    v8 = v6 - (result - qword_100804538);
    if ( v2 > v8 )
      return 0;
    if ( v2 != v8 )
    {
      v9 = (unsigned int *)(qword_100804538 + v6);
      if ( *(_BYTE *)(qword_100804538 + v6 + 8) )
      {
        if ( v2 + 32 > v8 )
          return result;
        v10 = v2 + (_DWORD)result - (_DWORD)qword_100804538;
        v11 = (unsigned int *)(qword_100804538 + v10);
        if ( qword_100804538 + v10 < (unsigned __int64)qword_100804548 )
          qword_100804548 = qword_100804538 + v10;
        *((_BYTE *)v11 + 8) = 0;
        *v11 = v6;
      }
      else
      {
        v12 = *v9;
        v10 = v2 + (_DWORD)result - (_DWORD)qword_100804538;
        if ( (unsigned int *)qword_100804548 == v9 )
          qword_100804548 = qword_100804538 + v10;
        v11 = (unsigned int *)(qword_100804538 + v10);
        *((_BYTE *)v11 + 8) = 0;
        *v11 = v12;
      }
      v11[1] = v7;
      *(_DWORD *)(result - 16) = v10;
      if ( *v11 != 0x200000 )
        *(_DWORD *)(v4 + *v11 + 4) = v10;
    }
  }
  return result;
}
