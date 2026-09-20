// _tcp_listen_with_backlog_and_err @ 0x1004431e0
__int64 __fastcall tcp_listen_with_backlog_and_err(__int64 a1, __int64 a2, char *a3)
{
  __int64 v5; // x20
  char v6; // w8
  _QWORD *v7; // x0
  int v8; // w8
  char v9; // w8
  __int64 *v10; // x9
  __int64 v11; // x8
  __int64 v12; // x9
  __int64 v13; // x0
  __int64 v14; // x1

  if ( a1 )
  {
    if ( *(_DWORD *)(a1 + 72) )
    {
      v5 = 0;
      v6 = -15;
    }
    else
    {
      v7 = memp_malloc(1u);
      v5 = (__int64)v7;
      if ( v7 )
      {
        v7[8] = *(_QWORD *)(a1 + 64);
        *((_DWORD *)v7 + 18) = 1;
        *((_DWORD *)v7 + 19) = *(_DWORD *)(a1 + 76);
        *((_DWORD *)v7 + 12) = *(_DWORD *)(a1 + 48);
        v8 = *(unsigned __int8 *)(a1 + 20);
        *((_BYTE *)v7 + 44) = v8;
        *((_BYTE *)v7 + 20) = v8;
        *(_DWORD *)v7 = *(_DWORD *)a1;
        if ( v8 == 6 )
        {
          *((_DWORD *)v7 + 1) = *(_DWORD *)(a1 + 4);
          *((_DWORD *)v7 + 2) = *(_DWORD *)(a1 + 8);
          *((_DWORD *)v7 + 3) = *(_DWORD *)(a1 + 12);
          v9 = *(_BYTE *)(a1 + 16);
        }
        else
        {
          v9 = 0;
          v7[1] = 0;
          *((_DWORD *)v7 + 1) = 0;
        }
        *((_BYTE *)v7 + 16) = v9;
        if ( *(_WORD *)(a1 + 78) || (*(_BYTE *)(a1 + 77) & 1) != 0 )
        {
          v10 = &tcp_bound_pcbs;
          v11 = tcp_bound_pcbs;
          if ( tcp_bound_pcbs == a1 )
          {
LABEL_16:
            *v10 = *(_QWORD *)(v11 + 56);
          }
          else
          {
            while ( v11 )
            {
              v12 = v11;
              v11 = *(_QWORD *)(v11 + 56);
              if ( v11 == a1 )
              {
                v10 = (__int64 *)(v12 + 56);
                v11 = a1;
                goto LABEL_16;
              }
            }
          }
          *(_QWORD *)(a1 + 56) = 0;
        }
        v13 = memp_free(0, (_QWORD *)a1);
        *(_QWORD *)(v5 + 80) = sub_100443338;
        *(_QWORD *)(v5 + 56) = tcp_listen_pcbs;
        tcp_listen_pcbs = v5;
        tcp_timer_needed(v13, v14);
        v6 = 0;
      }
      else
      {
        v6 = -1;
      }
    }
  }
  else
  {
    v5 = 0;
    v6 = -16;
  }
  if ( a3 )
    *a3 = v6;
  return v5;
}
