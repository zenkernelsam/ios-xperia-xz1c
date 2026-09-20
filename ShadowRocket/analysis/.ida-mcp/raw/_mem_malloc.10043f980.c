// _mem_malloc @ 0x10043f980
unsigned int *__fastcall mem_malloc(unsigned int a1)
{
  unsigned __int64 v1; // x12
  unsigned int *v3; // x9
  __int64 v4; // x10
  unsigned int v5; // w13
  unsigned int *v6; // x11
  __int64 v7; // x14
  __int64 v8; // x16
  __int64 v10; // x12
  __int64 v11; // x15
  __int64 v12; // x13
  bool v13; // zf

  if ( !a1 )
    return 0;
  v1 = a1 + 7 >= 0x10 ? (a1 + 7) & 0xFFFFFFF8 : 16LL;
  if ( (unsigned int)v1 > 0x200000 || (unsigned int)v1 < a1 )
    return 0;
  v3 = (unsigned int *)qword_100804548;
  v4 = qword_100804538;
  v5 = qword_100804548 - qword_100804538;
  if ( 0x200000 - (int)v1 <= (unsigned int)(qword_100804548 - qword_100804538) )
    return 0;
  while ( 1 )
  {
    v6 = (unsigned int *)(qword_100804538 + v5);
    v7 = *v6;
    if ( !*((_BYTE *)v6 + 8) )
    {
      v8 = v5 + 16LL;
      if ( v7 - v8 >= v1 )
        break;
    }
    v5 = *v6;
    if ( (unsigned int)v7 >= 0x200000 - (int)v1 )
      return 0;
  }
  if ( v7 - v8 >= v1 + 32 )
  {
    v10 = (unsigned int)(v1 + v8);
    v11 = qword_100804538 + v10;
    *(_BYTE *)(v11 + 8) = 0;
    *(_DWORD *)v11 = v7;
    *(_DWORD *)(v11 + 4) = v5;
    *v6 = v10;
    *((_BYTE *)v6 + 8) = 1;
    v12 = *(unsigned int *)(v4 + v10);
    if ( (_DWORD)v12 != 0x200000 )
      *(_DWORD *)(v4 + v12 + 4) = v10;
  }
  else
  {
    *((_BYTE *)v6 + 8) = 1;
  }
  if ( v6 == v3 )
  {
    if ( *((_BYTE *)v3 + 8) && v3 != (unsigned int *)qword_100804540 )
    {
      do
      {
        v3 = (unsigned int *)(v4 + *v3);
        if ( *((_BYTE *)v3 + 8) )
          v13 = v3 == (unsigned int *)qword_100804540;
        else
          v13 = 1;
      }
      while ( !v13 );
    }
    qword_100804548 = (__int64)v3;
  }
  return v6 + 4;
}
