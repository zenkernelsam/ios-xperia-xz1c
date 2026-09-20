// _tcp_write @ 0x100445cac
__int64 __fastcall tcp_write(__int64 a1, char *a2, __int64 a3, char a4)
{
  int v6; // w9
  unsigned int v7; // w11
  unsigned int v8; // w9
  char v9; // w8
  unsigned int v10; // w28
  _QWORD *v12; // x8
  _QWORD *v13; // x23
  __int64 v14; // x24
  unsigned __int16 v15; // w8
  unsigned int v16; // w8
  size_t v17; // x25
  _QWORD *v18; // x9
  _QWORD *v19; // x8
  unsigned int v20; // w26
  __int64 v21; // x21
  char v22; // w20
  char *v23; // x0
  char *v24; // x0
  char *v25; // x24
  _QWORD *v26; // x20
  _QWORD *v27; // x26
  int v28; // w22
  __int64 v29; // x21
  char *v30; // x0
  __int64 v31; // x27
  char *v32; // x0
  char *v33; // x24
  char *v34; // x0
  __int64 v35; // x0
  _QWORD *v36; // x27
  char v37; // w20
  int v38; // w21
  __int16 v39; // w11
  _QWORD *v40; // x9
  _QWORD *v41; // x10
  _QWORD *v42; // x8
  __int64 v43; // x9
  int v44; // [xsp+14h] [xbp-6Ch]
  __int64 v45; // [xsp+18h] [xbp-68h]
  unsigned int v46; // [xsp+20h] [xbp-60h]
  char v47; // [xsp+24h] [xbp-5Ch]
  char *v48; // [xsp+28h] [xbp-58h]

  if ( !a1 )
    return (unsigned int)-16;
  if ( *(unsigned __int16 *)(a1 + 106) >= (unsigned int)(*(unsigned __int16 *)(a1 + 154) >> 1) )
    v6 = *(unsigned __int16 *)(a1 + 154) >> 1;
  else
    v6 = *(unsigned __int16 *)(a1 + 106);
  if ( v6 )
    v7 = v6;
  else
    v7 = *(unsigned __int16 *)(a1 + 106);
  if ( !a2 )
    return (unsigned int)-16;
  v8 = *(_DWORD *)(a1 + 72);
  v9 = -11;
  if ( v8 <= 7 && ((1 << v8) & 0x9C) != 0 )
  {
    if ( (_DWORD)a3 )
    {
      if ( *(unsigned __int16 *)(a1 + 156) < (unsigned int)a3 )
        goto LABEL_14;
      v10 = *(unsigned __int16 *)(a1 + 158);
      if ( v10 >= 0x42 )
        goto LABEL_14;
    }
    else
    {
      v10 = *(unsigned __int16 *)(a1 + 158);
    }
    v12 = *(_QWORD **)(a1 + 168);
    if ( !v12 )
    {
      v44 = 0;
      LODWORD(v17) = 0;
      v14 = 0;
      v13 = 0;
      v45 = 0;
      goto LABEL_40;
    }
    do
    {
      v13 = v12;
      v12 = (_QWORD *)*v12;
    }
    while ( v12 );
    v14 = 0;
    if ( !(_DWORD)a3 || !*((_WORD *)v13 + 8) || (v15 = *((_WORD *)v13 + 8) + 4 * (*((_BYTE *)v13 + 18) & 1), v7 == v15) )
    {
      v44 = 0;
      LODWORD(v17) = 0;
      v45 = 0;
      goto LABEL_40;
    }
    v16 = (unsigned __int16)(v7 - v15);
    if ( v16 >= (unsigned int)a3 )
      v17 = (unsigned int)a3;
    else
      v17 = v16;
    if ( (a4 & 1) != 0 )
    {
      v20 = v7;
      v21 = a3;
      v22 = a4;
      v24 = pbuf_alloc(0, v17, 640);
      if ( v24 )
      {
        v25 = v24;
        memcpy(*((void **)v24 + 1), a2, v17);
        v23 = v25;
        goto LABEL_39;
      }
    }
    else
    {
      v18 = (_QWORD *)v13[1];
      do
      {
        v19 = v18;
        v18 = (_QWORD *)*v18;
      }
      while ( v18 );
      if ( *((unsigned __int8 *)v19 + 20) <= 0x3Fu && (char *)(v19[1] + *((unsigned __int16 *)v19 + 9)) == a2 )
      {
        v45 = 0;
        v44 = v17;
        v14 = (__int64)v13;
LABEL_40:
        if ( (unsigned int)v17 < (unsigned int)a3 )
        {
          v48 = a2;
          v26 = 0;
          v27 = 0;
          v46 = v7;
          v47 = a4;
          while ( 1 )
          {
            v28 = (unsigned __int16)v17;
            v29 = a3;
            v17 = (unsigned __int16)(a3 - v17) >= v7 ? v7 : (unsigned __int16)(a3 - v17);
            if ( (a4 & 1) != 0 )
            {
              v34 = pbuf_alloc(0x3Cu, v17, 640);
              if ( !v34 )
                goto LABEL_66;
              v33 = v34;
              memcpy(*((void **)v34 + 1), &v48[v28], v17);
            }
            else
            {
              v30 = pbuf_alloc(0x3Cu, v17, 1);
              if ( !v30 )
                goto LABEL_66;
              v31 = (__int64)v30;
              *((_QWORD *)v30 + 1) = &v48[v28];
              v32 = pbuf_alloc(0x3Cu, 0, 640);
              if ( !v32 )
                goto LABEL_65;
              v33 = v32;
              pbuf_cat(v32, v31);
            }
            v10 += pbuf_clen(v33);
            if ( (unsigned __int16)v10 > 0x42u )
              break;
            v35 = sub_1004460E4(a1, v33, 0, (unsigned int)(*(_DWORD *)(a1 + 148) + v28), 0);
            if ( !v35 )
              goto LABEL_66;
            v14 = v35;
            v36 = (_QWORD *)v35;
            if ( v27 )
            {
              *v26 = v35;
              v36 = v27;
            }
            LOWORD(v17) = v17 + v28;
            a3 = v29;
            v26 = (_QWORD *)v35;
            v27 = v36;
            v7 = v46;
            a4 = v47;
            if ( (unsigned int)v29 <= (unsigned __int16)v17 )
              goto LABEL_58;
          }
          v31 = (__int64)v33;
LABEL_65:
          pbuf_free(v31);
LABEL_66:
          *(_WORD *)(a1 + 82) |= 0x80u;
          if ( v45 )
            pbuf_free(v45);
          if ( v27 )
            tcp_segs_free(v27);
          return (unsigned int)-1;
        }
        v36 = 0;
LABEL_58:
        if ( v45 )
        {
          v37 = a4;
          v38 = a3;
          pbuf_cat((_QWORD *)v13[1], v45);
          LODWORD(a3) = v38;
          a4 = v37;
          v39 = *(_WORD *)(v45 + 16);
        }
        else
        {
          v39 = v44;
          if ( !v44 )
          {
            if ( !v13 )
              v13 = (_QWORD *)(a1 + 168);
            goto LABEL_75;
          }
          v40 = (_QWORD *)v13[1];
          v41 = (_QWORD *)*v40;
          if ( *v40 )
          {
            do
            {
              v42 = v41;
              *((_WORD *)v40 + 8) += v44;
              v41 = (_QWORD *)*v41;
              v40 = v42;
            }
            while ( v41 );
          }
          else
          {
            v42 = (_QWORD *)v13[1];
          }
          *((_WORD *)v42 + 8) += v44;
          *((_WORD *)v42 + 9) += v44;
        }
        *((_WORD *)v13 + 8) += v39;
LABEL_75:
        *v13 = v36;
        *(_DWORD *)(a1 + 148) += a3;
        *(_WORD *)(a1 + 156) -= a3;
        *(_WORD *)(a1 + 158) = v10;
        v9 = 0;
        if ( v14 )
        {
          if ( (a4 & 2) == 0 )
          {
            v43 = *(_QWORD *)(v14 + 24);
            if ( v43 )
            {
              v9 = 0;
              *(_WORD *)(v43 + 12) |= 0x800u;
            }
          }
        }
        return (unsigned int)v9;
      }
      v20 = v7;
      v21 = a3;
      v22 = a4;
      v23 = pbuf_alloc(0, v17, 1);
      if ( v23 )
      {
        *((_QWORD *)v23 + 1) = a2;
LABEL_39:
        v45 = (__int64)v23;
        v44 = 0;
        v10 += pbuf_clen(v23);
        v14 = (__int64)v13;
        a4 = v22;
        a3 = v21;
        v7 = v20;
        goto LABEL_40;
      }
    }
LABEL_14:
    *(_WORD *)(a1 + 82) |= 0x80u;
    return (unsigned int)-1;
  }
  return (unsigned int)v9;
}
