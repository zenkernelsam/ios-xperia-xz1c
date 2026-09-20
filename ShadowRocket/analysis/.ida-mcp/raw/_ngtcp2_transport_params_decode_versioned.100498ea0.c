// _ngtcp2_transport_params_decode_versioned @ 0x100498ea0
__int64 __fastcall ngtcp2_transport_params_decode_versioned(int a1, _BYTE *a2, unsigned int *a3, unsigned __int64 a4)
{
  _BYTE *v4; // x8
  _BYTE *v5; // x19
  _BYTE *v6; // x20
  __int64 *v7; // x22
  unsigned int *v8; // x28
  __int64 result; // x0
  _BYTE *v10; // x0
  char *v11; // x0
  char *uint16; // x1
  char *v13; // x0
  char *v14; // x0
  char *v15; // x8
  size_t v16; // x2
  char *v17; // x0
  unsigned __int64 v18; // x8
  __int64 v19; // x8
  int v20; // w8
  unsigned int *uint32be; // x0
  unsigned int *v22; // x1
  unsigned __int64 v23; // x8
  unsigned int *v24; // x20
  unsigned __int64 v25; // x8
  _BYTE *v26; // [xsp+8h] [xbp-208h]
  _BYTE *v27; // [xsp+10h] [xbp-200h]
  _DWORD *v28; // [xsp+18h] [xbp-1F8h]
  int v29; // [xsp+3Ch] [xbp-1D4h] BYREF
  unsigned __int64 v30; // [xsp+40h] [xbp-1D0h] BYREF
  __int64 v31; // [xsp+48h] [xbp-1C8h] BYREF
  unsigned int *bytes; // [xsp+50h] [xbp-1C0h] BYREF
  _BYTE v33[344]; // [xsp+58h] [xbp-1B8h] BYREF

  v4 = v33;
  if ( a1 == 1 )
    v5 = a2;
  else
    v5 = v33;
  *((_OWORD *)v5 + 12) = 0u;
  v6 = v5 + 192;
  *((_OWORD *)v5 + 13) = 0u;
  *((_OWORD *)v5 + 14) = 0u;
  *((_QWORD *)v5 + 30) = 0;
  v7 = (__int64 *)(v5 + 240);
  *((_OWORD *)v5 + 6) = 0u;
  *((_OWORD *)v5 + 10) = 0u;
  *((_OWORD *)v5 + 8) = 0u;
  *(_OWORD *)(v5 + 248) = xmmword_10066FD50;
  *((_OWORD *)v5 + 11) = 0u;
  *((_OWORD *)v5 + 9) = 0u;
  *((_OWORD *)v5 + 7) = 0u;
  *((_OWORD *)v5 + 4) = 0u;
  *((_OWORD *)v5 + 5) = 0u;
  *((_OWORD *)v5 + 2) = 0u;
  *((_OWORD *)v5 + 3) = 0u;
  *(_OWORD *)v5 = 0u;
  *((_OWORD *)v5 + 1) = 0u;
  *(_OWORD *)(v5 + 264) = xmmword_10066FD60;
  *(_OWORD *)(v5 + 280) = 0u;
  *(_OWORD *)(v5 + 296) = 0u;
  *(_OWORD *)(v5 + 312) = 0u;
  *(_OWORD *)(v5 + 328) = 0u;
  v8 = (unsigned int *)((char *)a3 + a4);
  bytes = a3;
  if ( a4 < 2 )
  {
LABEL_81:
    if ( v8 == a3 )
      return 0;
    else
      return 4294967080LL;
  }
  else
  {
    if ( a1 == 1 )
      v4 = a2;
    v27 = v4;
    v28 = v5 + 312;
    while ( !(unsigned int)sub_100499454(&v31, &bytes, v8) )
    {
      switch ( v31 )
      {
        case 0LL:
          result = sub_10049955C(v5 + 96, &bytes, v8);
          if ( !(_DWORD)result )
          {
            v5[290] = 1;
            goto LABEL_80;
          }
          return result;
        case 1LL:
          if ( (unsigned int)sub_1004994C0(v5 + 240, &bytes, v8) )
            return 4294967080LL;
          v19 = -1000000;
          if ( (unsigned __int64)*v7 <= 0x10C6F7A0B5EDLL )
            v19 = 1000000 * *v7;
          *v7 = v19;
          goto LABEL_80;
        case 2LL:
          v20 = sub_100499454(&v30, &bytes, v8);
          result = 4294967080LL;
          if ( v20 || v30 != 16 || (unsigned __int64)((char *)v8 - (char *)bytes) < 0x10 )
            return result;
          bytes = (unsigned int *)ngtcp2_get_bytes(v5 + 294, (char *)bytes, 0x10u);
          v5[288] = 1;
          goto LABEL_80;
        case 3LL:
          v10 = v5 + 248;
          goto LABEL_67;
        case 4LL:
          v10 = v5 + 216;
          goto LABEL_67;
        case 5LL:
          v10 = v6;
          goto LABEL_67;
        case 6LL:
          v10 = v5 + 200;
          goto LABEL_67;
        case 7LL:
          v10 = v5 + 208;
          goto LABEL_67;
        case 8LL:
          if ( (unsigned int)sub_1004994C0(v5 + 224, &bytes, v8) )
            return 4294967080LL;
          v25 = *((_QWORD *)v5 + 28);
          goto LABEL_76;
        case 9LL:
          if ( (unsigned int)sub_1004994C0(v5 + 232, &bytes, v8) )
            return 4294967080LL;
          v25 = *((_QWORD *)v5 + 29);
LABEL_76:
          if ( v25 > 0x1000000000000000LL )
            return 4294967080LL;
          goto LABEL_80;
        case 10LL:
          if ( (unsigned int)sub_1004994C0(v5 + 264, &bytes, v8) || *((_QWORD *)v5 + 33) > 0x14u )
            return 4294967080LL;
          goto LABEL_80;
        case 11LL:
          if ( (unsigned int)sub_1004994C0(v5 + 272, &bytes, v8) )
            return 4294967080LL;
          v18 = *((_QWORD *)v5 + 34);
          if ( v18 >> 14 )
            return 4294967080LL;
          *((_QWORD *)v5 + 34) = 1000000 * v18;
          goto LABEL_80;
        case 12LL:
          if ( bytes == v8 || *(_BYTE *)bytes )
            return 4294967080LL;
          bytes = (unsigned int *)((char *)bytes + 1);
          v5[289] = 1;
          goto LABEL_80;
        case 13LL:
          if ( (unsigned int)sub_100499454(&v30, &bytes, v8) )
            return 4294967080LL;
          result = 4294967080LL;
          if ( v30 < 0x29 || (char *)v8 - (char *)bytes < v30 )
            return result;
          v11 = ngtcp2_get_bytes(v5 + 36, (char *)bytes, 4u);
          uint16 = (char *)ngtcp2_get_uint16((_WORD *)v5 + 17, v11);
          if ( *((_WORD *)v5 + 17) || *((_DWORD *)v5 + 9) )
          {
            v5[33] = 2;
            v5[76] = 1;
          }
          v13 = ngtcp2_get_bytes(v5 + 56, uint16, 0x10u);
          v14 = (char *)ngtcp2_get_uint16((_WORD *)v5 + 25, v13);
          v15 = v14;
          if ( *((_WORD *)v5 + 25) || *(_OWORD *)(v5 + 56) != 0 )
          {
            v5[49] = 30;
            v5[77] = 1;
          }
          v16 = (unsigned __int8)*v14;
          *(_QWORD *)v5 = v16;
          result = 4294967080LL;
          if ( (unsigned int)(v16 - 21) < 0xFFFFFFEC || v30 != v16 + 41 )
            return result;
          v17 = ngtcp2_get_bytes(v5 + 8, v15 + 1, v16);
          bytes = (unsigned int *)ngtcp2_get_bytes(v5 + 78, v17, 0x10u);
          v5[293] = 1;
          goto LABEL_80;
        case 14LL:
          v10 = v5 + 256;
          goto LABEL_67;
        case 15LL:
          result = sub_10049955C(v5 + 128, &bytes, v8);
          if ( (_DWORD)result )
            return result;
          v5[291] = 1;
          goto LABEL_80;
        case 16LL:
          result = sub_10049955C(v5 + 160, &bytes, v8);
          if ( (_DWORD)result )
            return result;
          v5[292] = 1;
          goto LABEL_80;
        case 17LL:
          if ( (unsigned int)sub_100499454(&v30, &bytes, v8) || (char *)v8 - (char *)bytes < v30 )
            return 4294967080LL;
          result = 4294967080LL;
          if ( v30 < 4 || (v30 & 3) != 0 )
            return result;
          uint32be = ngtcp2_get_uint32be(v28, bytes);
          bytes = uint32be;
          if ( !*v28 )
            return 4294967080LL;
          if ( v30 < 5 )
            goto LABEL_79;
          v22 = uint32be;
          v26 = v6;
          v23 = v30 - 4;
          *((_QWORD *)v27 + 40) = uint32be;
          *((_QWORD *)v27 + 41) = v23;
          v24 = (unsigned int *)((char *)uint32be + v23);
          while ( v22 != v24 )
          {
            v22 = ngtcp2_get_uint32be(&v29, v22);
            if ( !v29 )
              return 4294967080LL;
          }
          bytes = v22;
          v6 = v26;
LABEL_79:
          v5[336] = 1;
          goto LABEL_80;
        case 18LL:
        case 19LL:
        case 20LL:
        case 21LL:
        case 22LL:
        case 23LL:
        case 24LL:
        case 25LL:
        case 26LL:
        case 27LL:
        case 28LL:
        case 29LL:
        case 30LL:
        case 31LL:
          goto LABEL_16;
        case 32LL:
          v10 = v5 + 280;
LABEL_67:
          if ( (unsigned int)sub_1004994C0(v10, &bytes, v8) )
            return 4294967080LL;
          goto LABEL_80;
        default:
          if ( v31 == 10930 )
          {
            if ( bytes == v8 || *(_BYTE *)bytes )
              return 4294967080LL;
            bytes = (unsigned int *)((char *)bytes + 1);
            v5[310] = 1;
          }
          else
          {
LABEL_16:
            if ( (unsigned int)sub_100499454(&v30, &bytes, v8) || (char *)v8 - (char *)bytes < v30 )
              return 4294967080LL;
            bytes = (unsigned int *)((char *)bytes + v30);
          }
LABEL_80:
          a3 = bytes;
          if ( (unsigned __int64)((char *)v8 - (char *)bytes) <= 1 )
            goto LABEL_81;
          break;
      }
    }
    return 4294967080LL;
  }
}
