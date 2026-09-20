// _nd6_input @ 0x10043fb48
__int64 __fastcall nd6_input(__int64 a1, __int64 a2)
{
  unsigned __int8 *v4; // x22
  unsigned int v5; // w8
  unsigned __int64 v6; // x23
  unsigned int v7; // w8
  unsigned int v8; // w9
  unsigned int v9; // w10
  unsigned int v10; // w11
  unsigned __int8 v11; // w12
  unsigned __int64 v13; // x8
  unsigned int v14; // w23
  unsigned int v15; // w24
  unsigned int v16; // w25
  unsigned int v17; // w26
  unsigned __int8 v18; // w27
  unsigned __int64 v19; // x8
  unsigned __int8 v20; // w12
  int v21; // w8
  unsigned __int8 v22; // w8
  int v23; // w0
  unsigned int v24; // w8
  unsigned __int8 *v26; // x22
  unsigned __int8 *v27; // x21
  __int64 v29; // x13
  unsigned __int8 *v30; // x14
  __int64 v31; // x21
  unsigned __int8 *v32; // x12
  __int64 v33; // x13
  __int64 v34; // x0
  __int64 v35; // x21
  int v36; // w23
  int v37; // w0
  bool v38; // w8
  int v39; // w0
  int v40; // w23
  int v41; // w24
  int v42; // w22
  int v43; // w25
  char v44; // w26
  int v45; // w0
  char *v46; // x23
  unsigned int v47; // w8
  unsigned int v48; // w8
  int v49; // w25
  unsigned __int16 v50; // w28
  int v51; // w0
  int v52; // w9
  __int16 v53; // w25
  unsigned __int8 *v54; // x8
  unsigned int v55; // w0
  __int64 v56; // x2
  int v57; // w9
  size_t v58; // x2
  __int64 v59; // x9
  __int64 v60; // x8
  __int128 v61; // q0
  __int64 v62; // x11
  unsigned int v63; // w10
  unsigned int v64; // w8
  _QWORD *v65; // x13
  __int64 v66; // x9
  _DWORD *v67; // x10
  unsigned int v68; // w8
  unsigned int v69; // w9
  char *v70; // x8
  int v71; // w0
  char *v72; // x27
  char *v73; // x8
  __int64 i; // x22
  int v75; // w0
  int v76; // w0
  char *v77; // x8
  _BYTE *v78; // x23
  int v79; // w21
  int v80; // w0
  char *v81; // x23
  _DWORD v82[4]; // [xsp+Ch] [xbp-84h] BYREF
  char v83; // [xsp+1Ch] [xbp-74h]
  __int128 v84; // [xsp+20h] [xbp-70h] BYREF
  unsigned __int8 v85; // [xsp+30h] [xbp-60h]

  v4 = *(unsigned __int8 **)(a1 + 8);
  v5 = *v4;
  if ( v5 <= 0x86 )
  {
    if ( v5 == 2 )
    {
      if ( *(unsigned __int16 *)(a1 + 18) >= 0x30u )
      {
        v84 = *((_OWORD *)v4 + 2);
        if ( (v84 & 0xC0FF) == 0x80FE || (v21 = v84 & 0x8FFF, v21 == 767) || v21 == 511 )
          v22 = *(_BYTE *)(a2 + 214) + 1;
        else
          v22 = 0;
        v85 = v22;
        v23 = sub_100440D5C(&v84);
        if ( (v23 & 0x80000000) == 0 )
        {
          v24 = bswap32(*((_DWORD *)v4 + 1));
          if ( v24 >= 0xFFFF )
            LOWORD(v24) = -1;
          *((_WORD *)&destination_cache + 24 * v23 + 20) = v24;
        }
      }
      return pbuf_free(a1);
    }
    if ( v5 == 134 )
    {
      if ( *(unsigned __int16 *)(a1 + 18) > 0xFu
        && (xmmword_100804E3C & 0xC0FF) == 0x80FE
        && *(unsigned __int8 *)(qword_100804E30 + 7) == 255
        && !v4[1] )
      {
        v38 = *(unsigned __int8 *)(a2 + 215) >= 3u && (unsigned int)sub_100440A88(a2) != 0;
        *(_BYTE *)(a2 + 215) = v38;
        v45 = sub_100440BCC(a2);
        if ( (v45 & 0x80000000) == 0 || (v45 = sub_100440C5C(a2), (v45 & 0x80000000) == 0) )
        {
          v46 = (char *)&default_router_list + 16 * v45;
          *((_DWORD *)v46 + 2) = bswap32(*((unsigned __int16 *)v4 + 3)) >> 16;
          v47 = *((_DWORD *)v4 + 3);
          if ( v47 )
            retrans_timer = bswap32(v47);
          v48 = *((_DWORD *)v4 + 2);
          if ( v48 )
            reachable_time = bswap32(v48);
          v46[12] = v4[5];
          if ( *(unsigned __int16 *)(a1 + 16) < 0x12u )
            return pbuf_free(a1);
          v49 = 16;
          v50 = 16;
          while ( 1 )
          {
            v51 = pbuf_try_get_at(a1, v50 | 1u);
            if ( v51 < 1 )
              break;
            v52 = *(unsigned __int16 *)(a1 + 16);
            if ( v52 - v49 < 8 * (unsigned __int8)v51 )
              break;
            v53 = 8 * (unsigned __int8)v51;
            if ( *(unsigned __int16 *)(a1 + 18) == v52 )
            {
              v54 = (unsigned __int8 *)(*(_QWORD *)(a1 + 8) + v50);
              v55 = 8 * (unsigned __int8)v51;
            }
            else
            {
              v56 = 8 * (unsigned int)(unsigned __int8)v51;
              if ( (unsigned __int8)v51 >= 5u )
              {
                if ( (unsigned int)pbuf_get_at(a1, v50, v56) != 25 )
                  return pbuf_free(a1);
                v56 = 32;
              }
              v55 = pbuf_copy_partial(a1, &unk_100804590, v56, v50);
              v54 = (unsigned __int8 *)&unk_100804590;
            }
            v57 = *v54;
            switch ( v57 )
            {
              case 5:
                if ( v55 < 8 )
                  return pbuf_free(a1);
                v68 = bswap32(*((_DWORD *)v54 + 1));
                if ( (v68 - 1280) >> 8 <= 0xFA )
                {
                  v69 = *(unsigned __int16 *)(a2 + 200);
                  if ( *(_WORD *)(a2 + 200) )
                  {
                    if ( v69 >= *(unsigned __int16 *)(a2 + 202) )
                      v69 = *(unsigned __int16 *)(a2 + 202);
                    if ( v68 > v69 )
                      LOWORD(v68) = v69;
                  }
                  *(_WORD *)(a2 + 202) = v68;
                }
                break;
              case 3:
                if ( v55 < 0x20 )
                  return pbuf_free(a1);
                v61 = *((_OWORD *)v54 + 1);
                if ( (v61 & 0xC0FF) != 0x80FE && (char)v54[3] < 0 && v54[2] == 64 )
                {
                  v62 = 0;
                  v63 = *((_DWORD *)v54 + 1);
                  v64 = bswap32(v63);
                  v65 = &unk_100B1DB18;
                  while ( *(v65 - 2) != (_QWORD)v61 || *(_BYTE *)v65 || v65[1] != a2 )
                  {
                    ++v62;
                    v65 += 5;
                    if ( v62 == 5 )
                    {
                      LODWORD(v66) = 255;
                      goto LABEL_134;
                    }
                  }
                  LODWORD(v66) = (unsigned __int8)v62;
                  if ( (v62 & 0x80) == 0 )
                    goto LABEL_151;
LABEL_134:
                  if ( v63 )
                  {
                    v66 = 0;
                    v67 = &unk_100B1DB28;
                    while ( *((_QWORD *)v67 - 1) && *v67 )
                    {
                      ++v66;
                      v67 += 10;
                      if ( v66 == 5 )
                        goto LABEL_148;
                    }
                    LODWORD(v66) = (unsigned __int8)v66;
                    *((_QWORD *)v67 - 1) = a2;
                    *((_OWORD *)v67 - 2) = v61;
                    *((_BYTE *)v67 - 16) = 0;
                  }
LABEL_151:
                  if ( (v66 & 0x80) == 0 )
                    *((_DWORD *)&prefix_list + 10 * (unsigned int)v66 + 8) = v64;
                }
                break;
              case 1:
                v58 = *(unsigned __int8 *)(a2 + 210);
                if ( (int)v58 + 2 > v55 )
                  return pbuf_free(a1);
                v59 = *(_QWORD *)v46;
                if ( *(_QWORD *)v46 && *(_BYTE *)(v59 + 48) == 1 )
                {
                  memcpy((void *)(v59 + 32), v54 + 2, v58);
                  v60 = *(_QWORD *)v46;
                  *(_BYTE *)(v60 + 48) = 2;
                  *(_DWORD *)(v60 + 52) = reachable_time;
                }
                break;
            }
LABEL_148:
            v50 += v53;
            v49 = v50;
            if ( *(unsigned __int16 *)(a1 + 16) - v50 <= 1 )
              return pbuf_free(a1);
          }
        }
      }
      return pbuf_free(a1);
    }
    return pbuf_free(a1);
  }
  switch ( v5 )
  {
    case 0x87u:
      v13 = *(unsigned __int16 *)(a1 + 18);
      if ( (unsigned int)v13 <= 0x17 )
        return pbuf_free(a1);
      v14 = *((_DWORD *)v4 + 2);
      v15 = *((_DWORD *)v4 + 3);
      *(_QWORD *)&v84 = __PAIR64__(v15, v14);
      v16 = *((_DWORD *)v4 + 4);
      v17 = *((_DWORD *)v4 + 5);
      *((_QWORD *)&v84 + 1) = __PAIR64__(v17, v16);
      v18 = (v14 & 0xC0FF) == 0x80FE ? *(_BYTE *)(a2 + 214) + 1 : 0;
      v85 = v18;
      if ( *(unsigned __int8 *)(qword_100804E30 + 7) != 255 )
        return pbuf_free(a1);
      if ( (_BYTE)v14 == 0xFF || v4[1] != 0 )
        return pbuf_free(a1);
      if ( (unsigned int)v13 < 0x1A )
      {
        v26 = 0;
      }
      else if ( 8 * (unsigned __int64)v4[25] + 24 <= v13 )
      {
        v26 = v4 + 24;
      }
      else
      {
        v26 = 0;
      }
      v31 = a2 + 80;
      v32 = (unsigned __int8 *)(a2 + 96);
      v33 = 152;
      while ( (*(_BYTE *)(a2 + v33) & 0x10) == 0
           && ((*(_BYTE *)(a2 + v33) & 8) == 0
            || (_DWORD)xmmword_100804E3C
            || __PAIR64__(DWORD1(xmmword_100804E3C), 0) != DWORD2(xmmword_100804E3C)
            || HIDWORD(xmmword_100804E3C))
           || v14 != *((_DWORD *)v32 - 4)
           || v15 != *((_DWORD *)v32 - 3)
           || v16 != *((_DWORD *)v32 - 2)
           || v17 != *((_DWORD *)v32 - 1)
           || *v32 != v18 )
      {
        v32 += 24;
        if ( ++v33 == 155 )
          return pbuf_free(a1);
      }
      if ( !(_DWORD)xmmword_100804E3C
        && __PAIR64__(DWORD1(xmmword_100804E3C), 0) == DWORD2(xmmword_100804E3C)
        && !HIDWORD(xmmword_100804E3C) )
      {
        for ( i = 0; i != 3; ++i )
        {
          if ( *(_BYTE *)(a2 + i + 152) )
          {
            if ( v14 == *(_DWORD *)v31
              && v15 == *(_DWORD *)(v31 + 4)
              && v16 == *(_DWORD *)(v31 + 8)
              && v17 == *(_DWORD *)(v31 + 12)
              && *(unsigned __int8 *)(v31 + 16) == v18 )
            {
              sub_100440740(a2, v31, 34);
              if ( (*(_BYTE *)(a2 + i + 152) & 8) != 0 )
                netif_ip6_addr_set_state(a2, (unsigned int)(char)i, 64);
            }
          }
          v31 += 24;
        }
        return pbuf_free(a1);
      }
      if ( !v26 )
        return pbuf_free(a1);
      v76 = sub_1004405DC(&xmmword_100804E3C);
      if ( v76 < 0 )
      {
        v80 = sub_1004408B4();
        if ( v80 < 0 )
          return pbuf_free(a1);
        v79 = v80;
        v81 = (char *)&neighbor_cache + 56 * v80;
        *((_QWORD *)v81 + 3) = a2;
        memcpy(v81 + 32, v26 + 2, *(unsigned __int8 *)(a2 + 210));
        *(_OWORD *)v81 = xmmword_100804E3C;
        v81[16] = byte_100804E4C;
        v78 = v81 + 48;
      }
      else
      {
        v77 = (char *)&neighbor_cache + 56 * v76;
        v78 = v77 + 48;
        if ( v77[48] != 1 )
        {
LABEL_189:
          sub_100440740(a2, &v84, 96);
          return pbuf_free(a1);
        }
        v79 = v76;
        *((_QWORD *)v77 + 3) = a2;
        memcpy(v77 + 32, v26 + 2, *(unsigned __int8 *)(a2 + 210));
      }
      *v78 = 4;
      *((_DWORD *)&neighbor_cache + 14 * v79 + 13) = 5;
      goto LABEL_189;
    case 0x89u:
      v19 = *(unsigned __int16 *)(a1 + 18);
      if ( (unsigned int)v19 < 0x28 )
        return pbuf_free(a1);
      v84 = *(_OWORD *)(v4 + 24);
      v20 = (v84 & 0xC0FF) == 0x80FE ? *(_BYTE *)(a2 + 214) + 1 : 0;
      v85 = v20;
      if ( (xmmword_100804E3C & 0xC0FF) != 0x80FE
        || *(unsigned __int8 *)(qword_100804E30 + 7) != 255
        || (_BYTE)v84 == 0xFF
        || v4[1] )
      {
        return pbuf_free(a1);
      }
      if ( (unsigned int)v19 < 0x2A )
        v27 = 0;
      else
        v27 = 8 * (unsigned __int64)v4[41] + 40 <= v19 ? v4 + 40 : 0LL;
      v39 = sub_100440D5C(&v84);
      if ( v39 < 0 )
        return pbuf_free(a1);
      v40 = *((_DWORD *)v4 + 2);
      v41 = *((_DWORD *)v4 + 3);
      v82[0] = v40;
      v82[1] = v41;
      v43 = *((_DWORD *)v4 + 4);
      v42 = *((_DWORD *)v4 + 5);
      v82[2] = v43;
      v82[3] = v42;
      v44 = (v40 & 0xC0FF) == 0x80FE ? *(_BYTE *)(a2 + 214) + 1 : 0;
      v83 = v44;
      v70 = (char *)&destination_cache + 48 * v39;
      *((_DWORD *)v70 + 5) = v40;
      *((_DWORD *)v70 + 6) = v41;
      *((_DWORD *)v70 + 7) = v43;
      *((_DWORD *)v70 + 8) = v42;
      v70[36] = v44;
      if ( !v27 || *v27 != 2 )
        return pbuf_free(a1);
      v71 = sub_1004405DC(v82);
      if ( v71 < 0 )
      {
        v75 = sub_1004408B4();
        if ( v75 < 0 )
          return pbuf_free(a1);
        v72 = (char *)&neighbor_cache + 56 * v75;
        *((_QWORD *)v72 + 3) = a2;
        memcpy(v72 + 32, v27 + 2, *(unsigned __int8 *)(a2 + 210));
        *(_DWORD *)v72 = v40;
        *((_DWORD *)v72 + 1) = v41;
        *((_DWORD *)v72 + 2) = v43;
        *((_DWORD *)v72 + 3) = v42;
        v72[16] = v44;
      }
      else
      {
        if ( *((_BYTE *)&neighbor_cache + 56 * v71 + 48) != 1 )
          return pbuf_free(a1);
        v72 = (char *)&neighbor_cache + 56 * v71;
        memcpy(v72 + 32, v27 + 2, *(unsigned __int8 *)(a2 + 210));
      }
      v72[48] = 4;
      *((_DWORD *)v72 + 13) = 5;
      return pbuf_free(a1);
    case 0x88u:
      v6 = *(unsigned __int16 *)(a1 + 18);
      if ( (unsigned int)v6 > 0x17 )
      {
        v7 = *((_DWORD *)v4 + 2);
        v8 = *((_DWORD *)v4 + 3);
        *(_QWORD *)&v84 = __PAIR64__(v8, v7);
        v9 = *((_DWORD *)v4 + 4);
        v10 = *((_DWORD *)v4 + 5);
        *((_QWORD *)&v84 + 1) = __PAIR64__(v10, v9);
        v11 = (v7 & 0xC0FF) == 0x80FE ? *(_BYTE *)(a2 + 214) + 1 : 0;
        v85 = v11;
        if ( *(unsigned __int8 *)(qword_100804E30 + 7) == 255 && (_BYTE)v7 != 0xFF && v4[1] == 0 )
        {
          if ( (unsigned __int8)qword_100804E54 == 0xFF )
          {
            v29 = 0;
            v30 = (unsigned __int8 *)(a2 + 96);
            do
            {
              if ( (*(unsigned __int8 *)(a2 + v29 + 152) | 0x40) != 0x40
                && v7 == *((_DWORD *)v30 - 4)
                && v8 == *((_DWORD *)v30 - 3)
                && v9 == *((_DWORD *)v30 - 2)
                && v10 == *((_DWORD *)v30 - 1)
                && *v30 == v11 )
              {
                netif_ip6_addr_set_state(a2, (unsigned int)(char)v29, 64);
                return pbuf_free(a1);
              }
              ++v29;
              v30 += 24;
            }
            while ( v29 != 3 );
            if ( (unsigned int)v6 > 0x19 && 8 * (unsigned __int64)v4[25] + 24 <= v6 )
            {
              v37 = sub_1004405DC(&v84);
              if ( (v37 & 0x80000000) == 0 && (v4[4] & 0x20) != 0 )
                memcpy((char *)&neighbor_cache + 56 * v37 + 32, v4 + 26, *(unsigned __int8 *)(a2 + 210));
            }
            return pbuf_free(a1);
          }
          v34 = sub_1004405DC(&v84);
          if ( (v34 & 0x80000000) == 0 )
          {
            v35 = v34;
            if ( (v4[4] & 0x20) == 0 && *((_BYTE *)&neighbor_cache + 56 * (int)v34 + 48) != 1 )
            {
              v36 = v34;
LABEL_162:
              v73 = (char *)&neighbor_cache + 56 * v36;
              *((_QWORD *)v73 + 3) = a2;
              v73[48] = 2;
              *((_DWORD *)v73 + 13) = reachable_time;
              if ( *((_QWORD *)v73 + 5) )
                sub_100440654(v35);
              return pbuf_free(a1);
            }
            if ( (unsigned int)v6 > 0x19 && 8 * (unsigned __int64)v4[25] + 24 <= v6 )
            {
              v36 = v34;
              memcpy((char *)&neighbor_cache + 56 * (int)v34 + 32, v4 + 26, *(unsigned __int8 *)(a2 + 210));
              goto LABEL_162;
            }
          }
        }
      }
      break;
  }
  return pbuf_free(a1);
}
