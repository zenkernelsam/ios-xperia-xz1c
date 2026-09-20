// _pcre_fullinfo @ 0x1004b3224
__int64 __fastcall pcre_fullinfo(__int64 a1, __int64 a2, int a3, __int64 *a4)
{
  __int64 result; // x0
  unsigned int *v6; // x9
  unsigned int v7; // w10
  __int64 v8; // x8
  int v9; // w8

  result = 4294967294LL;
  if ( a1 && a4 )
  {
    if ( a2 && (*(_BYTE *)a2 & 1) != 0 )
      v6 = *(unsigned int **)(a2 + 8);
    else
      v6 = 0;
    if ( *(_DWORD *)a1 == 1346589253 )
    {
      v7 = *(_DWORD *)(a1 + 12);
      if ( (v7 & 1) != 0 )
      {
        switch ( a3 )
        {
          case 0:
            result = 0;
            v8 = *(_DWORD *)(a1 + 8) & 0x27FF7A7F;
            goto LABEL_53;
          case 1:
            result = 0;
            v8 = *(unsigned int *)(a1 + 4);
            goto LABEL_53;
          case 2:
            result = 0;
            v9 = *(unsigned __int16 *)(a1 + 30);
            goto LABEL_60;
          case 3:
            result = 0;
            v9 = *(unsigned __int16 *)(a1 + 32);
            goto LABEL_60;
          case 4:
            if ( (v7 & 0x10) != 0 )
              goto LABEL_58;
            if ( (v7 & 0x100) != 0 )
              v9 = -1;
            else
              v9 = -2;
            goto LABEL_59;
          case 5:
            if ( !v6 || (v6[1] & 1) == 0 )
              goto LABEL_51;
            v8 = *(_QWORD *)(a2 + 8) + 8LL;
            goto LABEL_52;
          case 6:
            if ( (v7 & 0x40) == 0 )
              goto LABEL_46;
            goto LABEL_47;
          case 7:
            result = 0;
            v9 = *(unsigned __int16 *)(a1 + 36);
            goto LABEL_60;
          case 8:
            result = 0;
            v9 = *(unsigned __int16 *)(a1 + 38);
            goto LABEL_60;
          case 9:
            result = 0;
            v8 = a1 + *(unsigned __int16 *)(a1 + 34);
            goto LABEL_53;
          case 10:
            if ( v6 )
              v8 = *v6;
            else
LABEL_51:
              v8 = 0;
LABEL_52:
            result = 0;
            goto LABEL_53;
          case 11:
            result = 0;
            v8 = (__int64)&_pcre_default_tables;
LABEL_53:
            *a4 = v8;
            return result;
          case 12:
            result = 0;
            v9 = ((v7 >> 9) & 1) == 0;
            goto LABEL_60;
          case 13:
            result = 0;
            v9 = (v7 >> 10) & 1;
            goto LABEL_60;
          case 14:
            result = 0;
            v9 = (v7 >> 11) & 1;
            goto LABEL_60;
          case 15:
            if ( v6 && (v6[1] & 2) != 0 )
              v9 = v6[10];
            else
LABEL_46:
              v9 = -1;
            goto LABEL_59;
          case 16:
            if ( !a2 || (*(_BYTE *)a2 & 0x40) == 0 )
              goto LABEL_57;
            v9 = *(_QWORD *)(a2 + 56) != 0;
            goto LABEL_59;
          case 17:
            *a4 = 0;
            return 0;
          case 18:
            result = 0;
            v9 = *(unsigned __int16 *)(a1 + 28);
            goto LABEL_60;
          case 19:
            if ( (v7 & 0x10) == 0 )
              goto LABEL_57;
LABEL_58:
            v9 = *(unsigned __int16 *)(a1 + 24);
            goto LABEL_59;
          case 20:
            result = 0;
            v9 = (v7 >> 7) & 2;
            if ( (v7 & 0x10) != 0 )
              v9 = 1;
            goto LABEL_60;
          case 21:
            if ( (v7 & 0x40) != 0 )
LABEL_47:
              v9 = *(unsigned __int16 *)(a1 + 26);
            else
LABEL_57:
              v9 = 0;
LABEL_59:
            result = 0;
            goto LABEL_60;
          case 22:
            result = 0;
            v9 = (v7 >> 6) & 1;
            goto LABEL_60;
          case 23:
            if ( (v7 & 0x2000) == 0 )
              goto LABEL_63;
            result = 0;
            v9 = *(_DWORD *)(a1 + 16);
            goto LABEL_60;
          case 24:
            if ( (v7 & 0x4000) != 0 )
            {
              result = 0;
              v9 = *(_DWORD *)(a1 + 20);
LABEL_60:
              *(_DWORD *)a4 = v9;
            }
            else
            {
LABEL_63:
              result = 4294967263LL;
            }
            break;
          case 25:
            result = 0;
            v9 = (v7 >> 15) & 1;
            goto LABEL_60;
          default:
            return 4294967293LL;
        }
      }
      else
      {
        return 4294967268LL;
      }
    }
    else if ( *(_DWORD *)a1 == 1163019088 )
    {
      return 4294967267LL;
    }
    else
    {
      return 4294967292LL;
    }
  }
  return result;
}
