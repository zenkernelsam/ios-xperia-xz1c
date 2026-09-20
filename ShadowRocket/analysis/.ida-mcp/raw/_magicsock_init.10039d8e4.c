// _magicsock_init @ 0x10039d8e4
char *__fastcall magicsock_init(char *a1, unsigned __int64 a2, _OWORD *a3, _OWORD *a4, _OWORD *a5)
{
  char *result; // x0
  __int128 v10; // q1
  __int128 v11; // q0
  __int128 v12; // q0
  __int128 v13; // q1
  __int128 v14; // q3

  result = 0;
  if ( a1 )
  {
    if ( a2 >= 0x8F1E0 )
    {
      result = 0;
      if ( a3 )
      {
        if ( a4 && a5 )
        {
          bzero(a1, 0x8F1E0u);
          v10 = a3[1];
          *(_OWORD *)a1 = *a3;
          *((_OWORD *)a1 + 1) = v10;
          sub_1002B8824(a1 + 32, a3, "\t");
          v11 = a4[1];
          *((_OWORD *)a1 + 4) = *a4;
          *((_OWORD *)a1 + 5) = v11;
          sub_1002B8824(a1 + 96, a4, "\t");
          result = endpoint_manager_init(a1 + 128, 0x40610u);
          *((_QWORD *)a1 + 32978) = result;
          if ( result )
          {
            *((_OWORD *)a1 + 36631) = *a5;
            v12 = a5[1];
            v13 = a5[2];
            v14 = a5[4];
            *((_OWORD *)a1 + 36634) = a5[3];
            *((_OWORD *)a1 + 36635) = v14;
            *((_OWORD *)a1 + 36632) = v12;
            *((_OWORD *)a1 + 36633) = v13;
            return a1;
          }
        }
      }
    }
  }
  return result;
}
