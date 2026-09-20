// -[GCDXTLSParser readPaddingWithBytes:length:] @ 0x100234444
signed __int64 __cdecl -[GCDXTLSParser readPaddingWithBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4)
{
  size_t v4; // x23
  unsigned __int64 v5; // x19
  char *v6; // x22
  ssl_record_context_s *reader; // x24
  unsigned __int64 v8; // x8
  size_t v9; // x21
  __int64 v10; // x27
  __int64 v11; // x25
  __int64 v12; // x26
  size_t v13; // kr00_8
  _BYTE *v14; // x9
  char v15; // w8
  __int64 var5_high; // x20
  __int16 v18; // w8
  size_t v19; // x20
  int v20; // w0
  unsigned __int16 v21; // w8
  __int64 v22; // x20
  char *v23; // x22
  __int16 v24; // w9
  char v25; // w9
  char v26; // w8
  char v27; // w8
  unsigned __int16 v28; // w8
  unsigned __int16 v29; // w9
  unsigned __int16 v30; // w8
  unsigned __int64 v31; // x10
  char v32; // w8
  size_t v33; // x8
  GCDXTLSParser *v34; // x0
  bool v35; // zf
  char v36; // w9
  size_t v37; // x9
  size_t v38; // x8
  unsigned __int16 v39; // w9
  _BYTE *v40; // x9
  char v41; // w8
  char v42; // w9
  char v43; // w8
  unsigned __int8 *uuidBytes; // [xsp+0h] [xbp-70h]
  char *v46; // [xsp+8h] [xbp-68h]
  char *v47; // [xsp+10h] [xbp-60h]

  v5 = a4;
  v6 = a3;
  reader = self->_reader;
  v8 = *(unsigned __int16 *)((char *)&reader->var6 + 1);
  if ( *(unsigned __int16 *)((char *)&reader->var6 + 1) )
  {
    v9 = a4 - v8;
    if ( a4 <= v8 )
    {
      *(unsigned __int16 *)((char *)&reader->var6 + 1) = v8 - a4;
      return v5;
    }
    v6 = &a3[v8];
    *(unsigned __int16 *)((char *)&reader->var6 + 1) = 0;
    if ( !v9 )
      goto LABEL_4;
    goto LABEL_8;
  }
  v9 = a4;
  if ( a4 )
  {
LABEL_8:
    v12 = 0;
    v11 = 0;
    v10 = 0;
    v46 = (char *)(&reader[2].var4 + 1);
    v47 = (char *)&reader[1].var6 + 1;
    uuidBytes = self->_uuidBytes;
    while ( 2 )
    {
      v13 = v4;
      v4 = (unsigned __int8)*v6;
      switch ( reader->var3 )
      {
        case 0u:
          if ( (unsigned int)(v4 - 24) <= 0xFFFFFFFB )
            goto LABEL_67;
          v14 = &reader[2].var4 + 1;
          v15 = *v46;
          if ( (_DWORD)v4 == 22 )
          {
            v43 = v15 & 0xF3 | 4;
          }
          else
          {
            if ( (_DWORD)v4 != 20 || (v15 & 0x30) == 0 )
            {
              if ( (*v46 & 0xC) == 0 )
                goto LABEL_67;
              goto LABEL_132;
            }
            v43 = v15 & 0xC0;
            v14 = &reader[2].var4 + 1;
          }
          *v14 = v43;
LABEL_132:
          *(_WORD *)&reader->var2 = 256;
          ++v11;
          reader->var1 = 0;
          reader->var0 = v4;
          goto LABEL_102;
        case 1u:
          if ( (_DWORD)v4 != 3 )
            goto LABEL_67;
          ++v11;
          reader->var1 = 3;
          v27 = 2;
          goto LABEL_66;
        case 2u:
          if ( (unsigned int)v4 >= 5 )
            goto LABEL_67;
          ++v11;
          reader->var2 = v4;
          v27 = 3;
          goto LABEL_66;
        case 3u:
          ++v11;
          *(_WORD *)(&reader->var4 + 1) = (_WORD)v4 << 8;
          v27 = 4;
          goto LABEL_66;
        case 4u:
          v28 = *(_WORD *)(&reader->var4 + 1) | v4;
          *(_WORD *)(&reader->var4 + 1) = v28;
          if ( v28 >= 0x4101u )
          {
LABEL_67:
            v32 = 7;
            goto LABEL_129;
          }
          ++v11;
          if ( reader->var0 == 22 )
            v27 = 9;
          else
            v27 = 6;
          goto LABEL_66;
        case 6u:
          v29 = *(_WORD *)&reader[2].var1 - (v11 + v10);
          v30 = *(_WORD *)(&reader->var4 + 1) - v10;
          v31 = v30;
          if ( v9 < v30 )
            v31 = v9;
          if ( v31 >= v29 )
            v31 = (unsigned __int16)(*(_WORD *)&reader[2].var1 - (v11 + v10));
          *(_WORD *)&reader[2].var1 = v29 - v31;
          *(_WORD *)(&reader->var4 + 1) = v30 - v31;
          if ( (_DWORD)v31 != v30 )
          {
            HIBYTE(reader[1].var6) = HIBYTE(reader[1].var6) & 0xCF | 0x10;
            LOBYTE(reader[1].var7) = 6;
          }
          v6 += v31;
          v9 -= v31;
          if ( v29 == (unsigned __int16)v31 )
          {
            if ( *(_WORD *)&reader[2].var3 )
            {
              v10 = 0;
              v11 = 0;
              goto LABEL_119;
            }
            if ( HIBYTE(reader[1].var7) == 2 )
              *(unsigned __int16 *)((char *)&reader->var5 + 1) = 1;
            v10 = 0;
            v11 = 0;
            goto LABEL_128;
          }
          if ( v30 == (unsigned __int16)v31 )
          {
            v10 = 0;
            v11 = 0;
            goto LABEL_134;
          }
          v10 = 0;
LABEL_122:
          v11 = 0;
          goto LABEL_103;
        case 7u:
          v34 = self;
          if ( self->_version == 1 )
            goto LABEL_138;
          if ( !*(unsigned __int16 *)((char *)&reader->var5 + 1) && !self->_numberOfPacketToFilter )
            *v47 = *v47 & 0xFC | 1;
          v9 += v11;
          v6 -= v11;
          *(_WORD *)(&reader->var4 + 1) = *(_WORD *)&reader[2].var1;
          reader->var3 = 6;
          goto LABEL_122;
        case 9u:
          v35 = (_DWORD)v4 == 2;
          v36 = 10;
          goto LABEL_97;
        case 0xAu:
          *(unsigned __int16 *)((char *)&reader[2].var5 + 1) = 0;
          v26 = 11;
          goto LABEL_100;
        case 0xBu:
          *(unsigned __int16 *)((char *)&reader[2].var5 + 1) |= (_WORD)v4 << 8;
          v26 = 12;
          goto LABEL_100;
        case 0xCu:
          *(unsigned __int16 *)((char *)&reader[2].var5 + 1) |= v4;
          v26 = 13;
          goto LABEL_100;
        case 0xDu:
          v26 = 14;
          goto LABEL_100;
        case 0xEu:
          reader->var3 = 15;
          *(unsigned __int16 *)((char *)&reader[2].var6 + 1) = 32;
          *(&reader[2].var4 + 1) &= 0xCFu;
          goto LABEL_101;
        case 0xFu:
          v19 = *(unsigned __int16 *)((char *)&reader[2].var6 + 1);
          if ( v9 >= v19 )
            v4 = *(unsigned __int16 *)((char *)&reader[2].var6 + 1);
          else
            v4 = v9;
          v20 = memcmp((char *)&unk_1005C9498 - v19 + 32, v6, v4);
          *(&reader[2].var4 + 1) = *(&reader[2].var4 + 1) & 0xCF | (16 * (v20 == 0));
          if ( v9 >= v19 )
          {
            v21 = 0;
            if ( v20 )
              v42 = 17;
            else
              v42 = 6;
            reader->var3 = v42;
          }
          else
          {
            v21 = v19 - v9;
          }
          *(unsigned __int16 *)((char *)&reader[2].var6 + 1) = v21;
          v10 += v4;
          goto LABEL_111;
        case 0x11u:
          *(unsigned __int16 *)((char *)&reader[2].var6 + 1) = v4;
          if ( (_DWORD)v4 )
            v26 = 18;
          else
            v26 = 19;
          goto LABEL_100;
        case 0x12u:
          v37 = *(unsigned __int16 *)((char *)&reader[2].var6 + 1);
          if ( v9 >= v37 )
            v38 = *(unsigned __int16 *)((char *)&reader[2].var6 + 1);
          else
            v38 = v9;
          if ( v9 >= v37 )
          {
            v39 = 0;
            reader->var3 = 19;
          }
          else
          {
            v39 = v37 - v9;
          }
          *(unsigned __int16 *)((char *)&reader[2].var6 + 1) = v39;
          v10 += v38;
          v6 += v38;
          v9 -= v38;
          goto LABEL_103;
        case 0x13u:
          v35 = (_DWORD)v4 == 19;
          v36 = 20;
LABEL_97:
          if ( v35 )
            v26 = v36;
          else
            v26 = 6;
          goto LABEL_100;
        case 0x14u:
          v40 = &reader[2].var4 + 1;
          v41 = *v46 & 0xFC;
          if ( (unsigned int)v4 >= 5 )
          {
            *v46 = v41;
            v40 = (char *)&reader[1].var6 + 1;
            v41 = *v47 & 0xFC;
          }
          *v40 = v41 | 1;
          v26 = 6;
LABEL_100:
          reader->var3 = v26;
LABEL_101:
          ++v10;
          goto LABEL_102;
        case 0x15u:
          var5_high = HIBYTE(reader[1].var5);
          if ( 16 - var5_high >= v9 )
            v4 = v9;
          else
            v4 = 16 - var5_high;
          if ( memcmp(&uuidBytes[var5_high], v6, v4) )
            goto LABEL_137;
          HIBYTE(reader[1].var5) = var5_high + v4;
          if ( (unsigned __int8)(var5_high + v4) == 16 )
            reader->var3 = 22;
          v12 += v4;
LABEL_111:
          v6 += v4;
          v9 -= v4;
          goto LABEL_103;
        case 0x16u:
          if ( *(unsigned __int16 *)((char *)&reader->var5 + 1) || HIBYTE(reader[1].var7) == 1 )
            return v5;
          if ( (unsigned int)v4 >= 3 )
          {
LABEL_137:
            v34 = self;
LABEL_138:
            -[GCDXTLSParser cleanup](v34, "cleanup", uuidBytes);
            return v5;
          }
          ++v12;
          HIBYTE(reader[1].var7) = v4;
          v27 = 23;
LABEL_66:
          reader->var3 = v27;
LABEL_102:
          ++v6;
          --v9;
LABEL_103:
          if ( !v9 )
            goto LABEL_5;
          continue;
        case 0x17u:
          ++v12;
          reader->var3 = 24;
          *(_WORD *)&reader[2].var1 = (_WORD)v4 << 8;
          goto LABEL_102;
        case 0x18u:
          reader->var3 = 25;
          v18 = *(_WORD *)&reader[2].var1 | v4;
          *(_WORD *)&reader[2].var1 = v18;
          if ( v18 && self->_numberOfPacketToFilter )
            --self->_numberOfPacketToFilter;
          ++v12;
          goto LABEL_102;
        case 0x19u:
          ++v12;
          reader->var3 = 26;
          *(_WORD *)&reader[2].var3 = (_WORD)v4 << 8;
          goto LABEL_102;
        case 0x1Au:
          v22 = ~v12;
          v23 = v6 + 1;
          if ( --v9 )
            memmove(&v23[v22], v23, v9);
          v6 = &v23[v22];
          v5 += v22;
          v24 = *(_WORD *)&reader[2].var3 | v4;
          *(_WORD *)&reader[2].var3 = v24;
          if ( !*(_WORD *)&reader[2].var1 )
          {
            if ( !v24 )
              goto LABEL_120;
            v12 = 0;
LABEL_119:
            v32 = 27;
            goto LABEL_129;
          }
          v25 = *v47;
          if ( (*v47 & 0x30) != 0 )
          {
            v12 = 0;
            reader->var3 = reader[1].var7;
            HIBYTE(reader[1].var6) = v25 & 0xCF;
            goto LABEL_103;
          }
          if ( (*v47 & 3) != 0 )
          {
            v12 = 0;
            *(_WORD *)(&reader->var4 + 1) = *(_WORD *)&reader[2].var1;
            v32 = 6;
            goto LABEL_129;
          }
          v12 = 0;
LABEL_134:
          reader->var3 = 0;
          goto LABEL_103;
        case 0x1Bu:
          v33 = *(unsigned __int16 *)&reader[2].var3;
          if ( v9 >= v33 )
            v4 = *(unsigned __int16 *)&reader[2].var3;
          else
            v4 = v9;
          v9 -= v4;
          if ( v9 )
          {
            memmove(v6, &v6[v4], v9);
            LODWORD(v33) = *(unsigned __int16 *)&reader[2].var3;
          }
          v5 -= v4;
          *(_WORD *)&reader[2].var3 = v33 - v4;
          if ( (_DWORD)v33 == (unsigned __int16)v4 )
          {
            if ( (*v47 & 3) != 0 || HIBYTE(reader[1].var7) != 2 )
            {
LABEL_120:
              v12 = 0;
LABEL_128:
              v32 = 22;
LABEL_129:
              reader->var3 = v32;
            }
            else
            {
              v12 = 0;
              reader->var3 = 0;
              *(unsigned __int16 *)((char *)&reader->var5 + 1) = 1;
            }
          }
          else
          {
            v12 = 0;
          }
          goto LABEL_103;
        default:
          v4 = v13;
          goto LABEL_103;
      }
    }
  }
LABEL_4:
  v10 = 0;
  v11 = 0;
  v12 = 0;
LABEL_5:
  v5 -= v12;
  if ( v11 | v10 )
  {
    *(_WORD *)&reader[2].var1 -= v11 + v10;
    *(_WORD *)(&reader->var4 + 1) -= v10;
    LOBYTE(reader[1].var7) = reader->var3;
    HIBYTE(reader[1].var6) = HIBYTE(reader[1].var6) & 0xCF | 0x10;
  }
  return v5;
}
