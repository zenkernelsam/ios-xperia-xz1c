// _mem_free @ 0x10043f760
__int64 __fastcall mem_free(__int64 result)
{
  unsigned int *v1; // x9
  __int64 v2; // x8
  __int64 v3; // x14
  __int64 v5; // x11
  __int64 v6; // x10
  int v7; // w15
  unsigned int *v8; // x16
  __int64 v9; // x13
  __int64 v10; // x14
  __int64 v11; // x9

  if ( result && (result & 7) == 0 )
  {
    v1 = (unsigned int *)(result - 16);
    v2 = qword_100804538;
    v3 = qword_100804540;
    if ( result - 16 >= (unsigned __int64)qword_100804538 && result + 16 <= (unsigned __int64)qword_100804540 )
    {
      if ( *(_BYTE *)(result - 8) )
      {
        v5 = *(unsigned int *)(result - 16);
        if ( (unsigned int)v5 <= 0x200000 )
        {
          v6 = *(unsigned int *)(result - 12);
          if ( (unsigned int)v6 <= 0x200000 )
          {
            v7 = (_DWORD)v1 - qword_100804538;
            if ( (_DWORD)v6 == (_DWORD)v1 - (_DWORD)qword_100804538 || *(_DWORD *)(qword_100804538 + v6) == v7 )
            {
              v8 = (unsigned int *)(qword_100804538 + v5);
              if ( qword_100804538 + v5 == qword_100804540 || v8[1] == v7 )
              {
                *(_BYTE *)(result - 8) = 0;
                v9 = qword_100804548;
                if ( (unsigned __int64)v1 < qword_100804548 )
                {
                  qword_100804548 = result - 16;
                  v9 = result - 16;
                }
                if ( v8 != v1 && !*((_BYTE *)v8 + 8) && v8 != (unsigned int *)v3 )
                {
                  if ( (unsigned int *)v9 == v8 )
                  {
                    qword_100804548 = result - 16;
                    v9 = result - 16;
                  }
                  v5 = *v8;
                  *v1 = v5;
                  if ( (_DWORD)v5 == 0x200000 )
                  {
                    LODWORD(v5) = 0x200000;
                  }
                  else
                  {
                    *(_DWORD *)(v2 + v5 + 4) = v7;
                    v6 = *(unsigned int *)(result - 12);
                  }
                }
                v10 = v2 + v6;
                if ( (unsigned int *)(v2 + v6) != v1 && !*(_BYTE *)(v10 + 8) )
                {
                  if ( (unsigned int *)v9 == v1 )
                    qword_100804548 = v2 + v6;
                  *(_DWORD *)v10 = v5;
                  v11 = *v1;
                  if ( (_DWORD)v11 != 0x200000 )
                    *(_DWORD *)(v2 + v11 + 4) = v6;
                }
              }
            }
          }
        }
      }
    }
  }
  return result;
}
