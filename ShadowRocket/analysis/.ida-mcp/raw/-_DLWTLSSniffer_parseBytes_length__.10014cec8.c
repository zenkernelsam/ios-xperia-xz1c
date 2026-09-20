// -[DLWTLSSniffer parseBytes:length:] @ 0x10014cec8
int __cdecl -[DLWTLSSniffer parseBytes:length:](DLWTLSSniffer *self, SEL a2, const char *a3, unsigned __int64 a4)
{
  signed __int64 v5; // x21
  tls_record_s *record; // x23
  __int64 v8; // x8
  char v9; // w8
  unsigned __int16 v10; // w8
  unsigned __int16 v11; // w9
  __int64 var6; // x9
  signed __int64 v13; // x8
  char v14; // w9
  __int64 var9; // x9
  unsigned __int16 v16; // w8
  int v17; // w10
  __int64 v18; // x9
  unsigned __int16 v19; // w24
  tls_record_s *v20; // x8
  unsigned __int16 v21; // w9
  unsigned __int16 v22; // w8
  __int64 var5; // x9
  __int64 var3; // x9
  __int64 var10; // x9
  __int64 v26; // x8
  unsigned int v27; // w9
  unsigned __int16 v28; // w9
  unsigned int var4; // w9
  unsigned __int8 v30; // w8
  unsigned int v31; // w8
  unsigned int v32; // w9
  unsigned int v33; // w8
  int v34; // w8
  char *var13; // x10
  unsigned __int16 v36; // w9

  if ( a4 )
  {
    v5 = a4;
    while ( 1 )
    {
      record = self->record;
      v8 = *(unsigned __int8 *)a3;
      switch ( record->var0 )
      {
        case 0u:
          record->var1 = v8;
          record->var0 = 1;
          if ( (_DWORD)v8 == 22 )
            goto LABEL_66;
          return -1;
        case 1u:
          if ( (_DWORD)v8 != 3 )
            return -2;
          record->var2.var0 = 3;
          v9 = 2;
          goto LABEL_65;
        case 2u:
          if ( (unsigned int)v8 > 4 )
            return -3;
          record->var2.var1 = v8;
          v9 = 3;
          goto LABEL_65;
        case 3u:
          record->var4 = (_WORD)v8 << 8;
          v9 = 4;
          goto LABEL_65;
        case 4u:
          v22 = record->var4 | v8;
          record->var4 = v22;
          record->var0 = 5;
          if ( v22 >= 0x2Au )
            goto LABEL_66;
          return -4;
        case 5u:
          if ( (_DWORD)v8 != 1 )
            return -5;
          v9 = 6;
          goto LABEL_65;
        case 6u:
          record->var6 = 0;
          v9 = 7;
          goto LABEL_65;
        case 7u:
          record->var6 |= (_WORD)v8 << 8;
          v9 = 8;
          goto LABEL_65;
        case 8u:
          record->var6 |= v8;
          v9 = 9;
          goto LABEL_65;
        case 9u:
          v9 = 10;
          goto LABEL_65;
        case 0xAu:
          record->var0 = 11;
          record->var5 = 32;
          goto LABEL_66;
        case 0xBu:
          var5 = record->var5;
          v13 = v5 - var5;
          if ( v5 < var5 )
          {
            record->var5 = var5 - v5;
            goto LABEL_68;
          }
          a3 += var5;
          record->var5 = 0;
          v14 = 13;
          goto LABEL_61;
        case 0xDu:
          record->var3 = v8;
          if ( (unsigned int)v8 > 0x20 )
            return -6;
          var4 = record->var4;
          v30 = v8 + 39;
          if ( var4 < v30 )
            return -6;
          record->var4 = var4 - v30;
          v9 = 14;
          goto LABEL_65;
        case 0xEu:
          var3 = record->var3;
          v13 = v5 - var3;
          if ( v5 < var3 )
          {
            record->var3 = var3 - v5;
            goto LABEL_68;
          }
          a3 += var3;
          record->var3 = 0;
          v14 = 15;
LABEL_61:
          record->var0 = v14;
          v5 = v13;
LABEL_67:
          if ( !v5 )
            goto LABEL_68;
          break;
        case 0xFu:
          record->var6 = (_WORD)v8 << 8;
          v9 = 16;
          goto LABEL_65;
        case 0x10u:
          v31 = record->var6 | (unsigned int)v8;
          record->var6 = v31;
          if ( (v31 & 1) != 0 )
            return -7;
          v32 = record->var4;
          v33 = v31 + 2;
          if ( v33 > v32 )
            return -7;
          record->var4 = v32 - v33;
          v9 = 17;
          goto LABEL_65;
        case 0x11u:
          var6 = record->var6;
          v13 = v5 - var6;
          if ( v5 < var6 )
            goto LABEL_72;
          a3 += var6;
          record->var6 = 0;
          v14 = 18;
          goto LABEL_61;
        case 0x12u:
          record->var6 = v8;
          v27 = record->var4;
          if ( v27 <= (unsigned int)v8 )
            return -8;
          v28 = v27 + ~(_WORD)v8;
          record->var4 = v28;
          if ( !v28 )
            return -9;
          if ( v28 == 1 )
            return -10;
          if ( (_DWORD)v8 )
            v9 = 19;
          else
            v9 = 20;
LABEL_65:
          record->var0 = v9;
LABEL_66:
          ++a3;
          --v5;
          goto LABEL_67;
        case 0x13u:
          var6 = record->var6;
          v13 = v5 - var6;
          if ( v5 < var6 )
          {
LABEL_72:
            record->var6 = var6 - v5;
            goto LABEL_68;
          }
          a3 += var6;
          record->var6 = 0;
          v14 = 20;
          goto LABEL_61;
        case 0x14u:
          record->var7 = (_WORD)v8 << 8;
          v9 = 21;
          goto LABEL_65;
        case 0x15u:
          v16 = record->var7 | v8;
          record->var7 = v16;
          v17 = (unsigned __int16)(record->var4 - 2);
          record->var4 -= 2;
          if ( v17 != v16 )
            return -11;
          v9 = 22;
          goto LABEL_65;
        case 0x16u:
          record->var8 = (_WORD)v8 << 8;
          v9 = 23;
          goto LABEL_65;
        case 0x17u:
          record->var8 |= v8;
          v9 = 24;
          goto LABEL_65;
        case 0x18u:
          record->var9 = (_WORD)v8 << 8;
          v9 = 25;
          goto LABEL_65;
        case 0x19u:
          v10 = record->var9 | v8;
          record->var9 = v10;
          v11 = record->var4 - 4;
          record->var4 = v11;
          if ( v11 < (unsigned int)v10 )
            return -12;
          if ( record->var8 )
          {
            record->var4 = v11 - v10;
            v9 = 26;
          }
          else
          {
            v9 = 27;
          }
          goto LABEL_65;
        case 0x1Au:
          var9 = record->var9;
          v13 = v5 - var9;
          if ( v5 < var9 )
          {
            record->var9 = var9 - v5;
            goto LABEL_68;
          }
          a3 += var9;
          record->var9 = 0;
          v14 = 22;
          goto LABEL_61;
        case 0x1Bu:
          record->var11 = (_WORD)v8 << 8;
          v9 = 28;
          goto LABEL_65;
        case 0x1Cu:
          record->var11 |= v8;
          v9 = 30;
          goto LABEL_65;
        case 0x1Du:
          v18 = record->var5;
          if ( v5 >= (unsigned __int16)(record->var10 - v18) )
            v19 = record->var10 - v18;
          else
            v19 = v5;
          memcpy(&record->var13[v18], a3, v19);
          v20 = self->record;
          v21 = v20->var5 + v19;
          v20->var5 = v21;
          if ( v20->var10 == v21 )
          {
            var13 = v20->var13;
            if ( var13[v21 - 1] == 46 )
            {
              v36 = v21 - 1;
              v20->var5 = v36;
              var13[v36] = 0;
            }
            return 1;
          }
          a3 += v19;
          v5 -= v19;
          goto LABEL_67;
        case 0x1Eu:
          record->var12 = v8;
          v9 = 31;
          goto LABEL_65;
        case 0x1Fu:
          record->var10 = (_WORD)v8 << 8;
          v9 = 32;
          goto LABEL_65;
        case 0x20u:
          var10 = record->var10;
          record->var0 = 29;
          record->var5 = 0;
          v26 = var10 | v8;
          record->var10 = v26;
          if ( !(_DWORD)v26 )
            return -14;
          record->var13 = (char *)calloc(1u, v26 + 1);
          goto LABEL_66;
        default:
          v34 = record->var4;
          goto LABEL_69;
      }
    }
  }
LABEL_68:
  v34 = self->record->var4;
LABEL_69:
  if ( v34 )
    return 0;
  else
    return -13;
}
