// _tailscale_client_set_private_key @ 0x1003a4a8c
__int64 __fastcall tailscale_client_set_private_key(_OWORD **a1, _OWORD *a2)
{
  __int64 result; // x0
  __int128 v5; // q1
  __int128 v6; // q1
  __int64 v7; // x22
  void (__fastcall **v8)(_OWORD **, _OWORD *, __int64); // x23
  __int64 v9; // x21
  __int64 v10; // x20
  __int64 v11; // x8
  _OWORD **v12; // x9

  result = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      v5 = a2[1];
      *(_OWORD *)((char *)a1 + 535564) = *a2;
      *(_OWORD *)((char *)a1 + 535580) = v5;
      v6 = a2[1];
      *(_OWORD *)(a1 + 67905) = *a2;
      *(_OWORD *)(a1 + 67907) = v6;
      sub_1002B8824((char *)a1 + 535596, a2, &unk_10060B4A0);
      if ( !*a1 || (result = magicsock_set_private_key(*a1, a2), (_DWORD)result) )
      {
        if ( *((int *)a1 + 131940) >= 1 )
        {
          v7 = 0;
          v8 = (void (__fastcall **)(_OWORD **, _OWORD *, __int64))(a1 + 67896);
          do
          {
            v9 = (__int64)&a1[8246 * v7 + 2];
            if ( *(_BYTE *)(v9 + 65967) == 1 )
            {
              v10 = *(unsigned int *)(v9 + 65960);
              if ( *a1 )
                magicsock_set_derp_status((uint64_t)*a1, *(unsigned __int16 *)(v9 + 65964), 0);
              *(_BYTE *)(v9 + 65967) = 0;
              *(_DWORD *)(v9 + 65960) = -1;
              v11 = *((unsigned int *)a1 + 133972);
              if ( (int)v11 >= 1 )
              {
                v12 = a1 + 66962;
                while ( *((_BYTE *)v12 + 10) != 1 || *(_DWORD *)v12 != (_DWORD)v10 )
                {
                  v12 = (_OWORD **)((char *)v12 + 12);
                  if ( !--v11 )
                    goto LABEL_15;
                }
                *((_BYTE *)v12 + 10) = 0;
                *(_DWORD *)v12 = -1;
                if ( (v10 & 0x80000000) != 0 )
                  goto LABEL_18;
LABEL_16:
                if ( *v8 )
                  (*v8)(a1, a1[67904], v10);
                goto LABEL_18;
              }
LABEL_15:
              if ( (v10 & 0x80000000) == 0 )
                goto LABEL_16;
            }
LABEL_18:
            ++v7;
          }
          while ( v7 < *((int *)a1 + 131940) );
        }
        bzero(a1 + 2, 0x80D80u);
        *((_DWORD *)a1 + 131940) = 0;
        tailscale_client_clear_wg_peers((__int64)a1);
        return 1;
      }
    }
  }
  return result;
}
