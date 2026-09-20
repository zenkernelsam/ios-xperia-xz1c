// _tailscale_client_build_wg_config @ 0x1003a95a0
__int64 __fastcall tailscale_client_build_wg_config(__int64 a1, char a2, char *a3)
{
  __int64 result; // x0
  __int64 v6; // x28
  __int64 v7; // x20
  __int64 v8; // x21
  __int64 v9; // x23
  int v10; // w8
  __int64 v11; // x21
  _BYTE *v12; // x23
  int v13; // w8
  unsigned __int8 v14; // w9
  int *v15; // x24
  __int64 v16; // x21
  const char *v17; // x23
  int v18; // w8
  const char *selected_exit_node_id; // x0
  __int64 v20; // x27
  __int64 v21; // x14
  int v22; // w21
  __int64 v23; // x20
  bool v24; // w23
  char *v25; // x22
  __int128 v26; // q1
  __int128 v27; // q1
  char v28; // w8
  __int64 v29; // x28
  char v30; // w26
  __int64 v31; // x23
  int v32; // w21
  int v33; // w9
  __int64 v34; // x8
  char *v35; // x8
  int v36; // w9
  __int64 v37; // x8
  __int64 v38; // x10
  int v39; // w11
  __int64 v40; // x11
  __int16 v41; // w12
  int v42; // w13
  __int64 v43; // [xsp+8h] [xbp-98h]
  __int64 v44; // [xsp+10h] [xbp-90h]
  __int64 v45; // [xsp+18h] [xbp-88h]
  __int64 v46; // [xsp+20h] [xbp-80h]
  char *v47; // [xsp+28h] [xbp-78h]
  __int128 v49; // [xsp+36h] [xbp-6Ah] BYREF
  __int16 v50; // [xsp+46h] [xbp-5Ah]

  result = 0;
  if ( a1 )
  {
    if ( a3 )
    {
      bzero(a3, 0x19C38u);
      result = tailscale_client_get_netmap(a1);
      if ( result )
      {
        v6 = result;
        v7 = result + 126272;
        if ( *(int *)(result + 428) >= 1 )
        {
          v8 = 0;
          v9 = result + 360;
          do
          {
            v10 = *((_DWORD *)a3 + 18);
            if ( v10 >= 4 )
              break;
            *((_DWORD *)a3 + 18) = v10 + 1;
            sub_1003A9AC0(&a3[18 * v10], v9, *(unsigned __int8 *)(v9 + 16));
            ++v8;
            v9 += 17;
          }
          while ( v8 < *(int *)(v6 + 428) );
        }
        if ( *(int *)(v7 + 64) >= 1 )
        {
          v11 = 0;
          v12 = (_BYTE *)v7;
          do
          {
            v13 = *((_DWORD *)a3 + 55);
            if ( v13 >= 8 )
              break;
            *((_DWORD *)a3 + 55) = v13 + 1;
            if ( *v12
              || v12[1]
              || v12[2]
              || v12[3]
              || v12[4]
              || v12[5]
              || v12[6]
              || v12[7]
              || v12[8]
              || v12[9]
              || (unsigned __int8)v12[10] != 255 )
            {
              v14 = 0x80;
            }
            else
            {
              v14 = (unsigned __int8)v12[11] == 255 ? 32 : 0x80;
            }
            sub_1003A9AC0(&a3[18 * v13 + 76], v12, v14);
            ++v11;
            v12 += 16;
          }
          while ( v11 < *(int *)(v7 + 64) );
        }
        v15 = (int *)(a3 + 105452);
        if ( *(int *)(v7 + 324) >= 1 )
        {
          v16 = 0;
          v17 = (const char *)(v6 + 126340);
          v18 = *((_DWORD *)a3 + 120);
          do
          {
            if ( v18 >= 4 )
              break;
            strncpy(&a3[64 * (__int64)v18 + 224], v17, 0x3Fu);
            v18 = *((_DWORD *)a3 + 120) + 1;
            *((_DWORD *)a3 + 120) = v18;
            ++v16;
            v17 += 64;
          }
          while ( v16 < *(int *)(v7 + 324) );
        }
        selected_exit_node_id = (const char *)tailscale_client_get_selected_exit_node_id(a1);
        if ( selected_exit_node_id && *selected_exit_node_id )
          strncpy(a3 + 105456, selected_exit_node_id, 0x3Fu);
        a3[105520] = tailscale_client_get_exit_node_allow_lan_access(a1);
        if ( *(int *)(v6 + 62904) >= 1 )
        {
          v20 = 0;
          v43 = v6 + 440;
          v47 = a3 + 56300;
          v46 = v6 + 672;
          v21 = v6 + 1292;
          v44 = v6;
          while ( 1 )
          {
            v22 = *((_DWORD *)a3 + 14074);
            if ( v22 >= 64 )
              return *((_DWORD *)a3 + 14074) > 0;
            v45 = v21;
            v23 = v43 + 976 * v20;
            v24 = a3[105456] && strcmp((const char *)(v23 + 8), a3 + 105456) == 0;
            v25 = &a3[872 * v22 + 488];
            bzero(v25, 0x368u);
            v26 = *(_OWORD *)(v23 + 88);
            *(_OWORD *)v25 = *(_OWORD *)(v23 + 72);
            *((_OWORD *)v25 + 1) = v26;
            v27 = *(_OWORD *)(v23 + 120);
            *((_OWORD *)v25 + 2) = *(_OWORD *)(v23 + 104);
            *((_OWORD *)v25 + 3) = v27;
            *((_QWORD *)v25 + 8) = *(_QWORD *)v23;
            *((_WORD *)v25 + 36) = *(_WORD *)(v23 + 936);
            strncpy(v25 + 74, (const char *)(v23 + 8), 0x3Fu);
            strncpy(v25 + 138, (const char *)(v23 + 168), 0x3Fu);
            *((_WORD *)v25 + 101) = *(_WORD *)(v23 + 968);
            v28 = v24 ? 1 : *(_BYTE *)(v23 + 970);
            v25[204] = v28 & 1;
            if ( *(int *)(v23 + 776) >= 1 )
              break;
            v30 = 0;
LABEL_61:
            if ( *(int *)(v23 + 932) >= 1 )
            {
              v37 = 0;
              v38 = v45;
              do
              {
                v39 = *((_DWORD *)v25 + 217);
                if ( v39 >= 4 )
                  break;
                *((_DWORD *)v25 + 217) = v39 + 1;
                v40 = (__int64)&v25[20 * v39 + 788];
                v41 = *(_WORD *)(v38 + 16);
                v42 = *(unsigned __int8 *)(v38 + 18);
                *(_DWORD *)(v40 + 16) = 0;
                *(_QWORD *)v40 = 0;
                *(_QWORD *)(v40 + 8) = 0;
                *(_WORD *)(v40 + 16) = v41;
                *(_BYTE *)(v40 + 18) = v42;
                if ( v42 == 1 )
                  *(_OWORD *)v40 = *(_OWORD *)v38;
                else
                  *(_DWORD *)v40 = *(_DWORD *)(v38 + 12);
                ++v37;
                v38 += 20;
              }
              while ( v37 < *(int *)(v23 + 932) );
            }
            if ( (v30 & 1) != 0 )
              ++*((_DWORD *)a3 + 14074);
            ++v20;
            v46 += 976;
            v21 = v45 + 976;
            if ( v20 >= *(int *)(v44 + 62904) )
              return *((_DWORD *)a3 + 14074) > 0;
          }
          v29 = 0;
          v30 = 0;
          v31 = v46;
          while ( 1 )
          {
            v32 = *((_DWORD *)v25 + 196);
            if ( v32 >= 32 )
              goto LABEL_61;
            sub_1003A9AC0(&v49, v31, *(unsigned __int8 *)(v31 + 16));
            if ( (_BYTE)v50 )
            {
              if ( (a2 & 1) != 0 || (!HIBYTE(v50) ? (v33 = 32) : (v33 = 128), v33 == (unsigned __int8)v50) )
              {
LABEL_55:
                *((_DWORD *)v25 + 196) = v32 + 1;
                v34 = (__int64)&v25[18 * v32 + 205];
                *(_OWORD *)v34 = v49;
                *(_WORD *)(v34 + 16) = v50;
                if ( *v15 <= 2047 )
                {
                  v35 = &v47[24 * *v15];
                  *(_OWORD *)v35 = v49;
                  *((_WORD *)v35 + 8) = v50;
                  v36 = *v15;
                  *(_DWORD *)&v47[24 * v36 + 20] = *((_DWORD *)a3 + 14074);
                  *v15 = v36 + 1;
                }
                v30 = 1;
              }
            }
            else if ( (v25[204] & 1) != 0 )
            {
              goto LABEL_55;
            }
            ++v29;
            v31 += 17;
            if ( v29 >= *(int *)(v23 + 776) )
              goto LABEL_61;
          }
        }
        return *((_DWORD *)a3 + 14074) > 0;
      }
    }
  }
  return result;
}
