// __ZN6matrix19gaussianEliminationEv @ 0x1003f8d5c
__int64 __fastcall matrix::gaussianElimination(matrix *this)
{
  unsigned __int64 rows; // x21
  __int64 v3; // x26
  __int64 cols; // x22
  __int64 v5; // x23
  __int64 v6; // x25
  _OWORD *begin; // x8
  char *v8; // x10
  _QWORD *v9; // x9
  __int64 v10; // x11
  int v11; // w1
  __int64 v12; // x11
  _QWORD **v13; // x12
  _QWORD *v14; // t1
  int v15; // w11
  __int64 v16; // x12
  char *v18; // x11
  __int64 v19; // x10
  unsigned int v20; // w0
  unsigned int v21; // w20
  __int64 i; // x24
  __int64 v23; // x24
  __int64 v24; // x8
  unsigned int v25; // w20
  bool v26; // cc
  __int64 v27; // x28
  char v28; // w0
  __int64 v29; // x8
  __int64 j; // x23
  __int64 k; // x24
  __int64 v32; // x8
  unsigned int v33; // w20
  bool v34; // cc
  __int64 v35; // x27
  char v36; // w0
  __int64 v37; // x8
  __int64 v39; // [xsp+8h] [xbp-68h]
  __int64 v40; // [xsp+18h] [xbp-58h]

  rows = (unsigned int)this->rows;
  if ( (int)rows >= 1 )
  {
    v3 = 0;
    cols = (unsigned int)this->cols;
    v5 = -(__int64)(unsigned int)(rows - 1);
    v40 = 1;
    v6 = 1;
    do
    {
      begin = this->data.__begin_;
      v8 = (char *)this->data.__begin_ + 16 * v3;
      v9 = *(_QWORD **)v8;
      v10 = **(_QWORD **)v8;
      v11 = *(unsigned __int8 *)(v10 + v3);
      if ( !*(_BYTE *)(v10 + v3) )
      {
        v12 = 0;
        v13 = (_QWORD **)&begin[v6];
        while ( v5 != v12 )
        {
          v14 = *v13;
          v13 += 2;
          --v12;
          if ( *(_BYTE *)(*v14 + v3) )
          {
            v15 = v3 - v12;
            v16 = this->rows;
            if ( (int)v16 > v15 && v3 < v16 )
            {
              v18 = (char *)&begin[v15];
              v19 = *((_QWORD *)v8 + 1);
              begin[v3] = *(_OWORD *)v18;
              *(_QWORD *)v18 = v9;
              *((_QWORD *)v18 + 1) = v19;
              v11 = *(unsigned __int8 *)(**((_QWORD **)this->data.__begin_ + 2 * v3) + v3);
              goto LABEL_13;
            }
            return 0xFFFFFFFFLL;
          }
        }
        return 0xFFFFFFFFLL;
      }
LABEL_13:
      if ( v11 != 1 )
      {
        if ( !v11 )
          return 0xFFFFFFFFLL;
        v20 = galDivide(1, v11);
        if ( (int)cols >= 1 )
        {
          v21 = v20;
          for ( i = 0; i != cols; ++i )
            *(_BYTE *)(**((_QWORD **)this->data.__begin_ + 2 * v3) + i) = galMultiply(
                                                                            *(unsigned __int8 *)(**((_QWORD **)this->data.__begin_
                                                                                                  + 2 * v3)
                                                                                               + i),
                                                                            v21);
        }
      }
      v39 = v3 + 1;
      if ( v3 + 1 < rows )
      {
        v23 = v40;
        do
        {
          v24 = **((_QWORD **)this->data.__begin_ + 2 * v23);
          v25 = *(unsigned __int8 *)(v24 + v3);
          if ( *(_BYTE *)(v24 + v3) )
            v26 = (int)cols < 1;
          else
            v26 = 1;
          if ( !v26 )
          {
            v27 = 0;
            do
            {
              v28 = galMultiply(v25, *(unsigned __int8 *)(**((_QWORD **)this->data.__begin_ + 2 * v3) + v27));
              v29 = **((_QWORD **)this->data.__begin_ + 2 * v23);
              *(_BYTE *)(v29 + v27++) ^= v28;
            }
            while ( cols != v27 );
          }
          ++v23;
        }
        while ( v23 != rows );
      }
      ++v40;
      ++v5;
      ++v6;
      ++v3;
    }
    while ( v39 != rows );
    for ( j = 0; j != rows; ++j )
    {
      if ( j )
      {
        for ( k = 0; k != j; ++k )
        {
          v32 = **((_QWORD **)this->data.__begin_ + 2 * k);
          v33 = *(unsigned __int8 *)(v32 + j);
          if ( *(_BYTE *)(v32 + j) )
            v34 = (int)cols < 1;
          else
            v34 = 1;
          if ( !v34 )
          {
            v35 = 0;
            do
            {
              v36 = galMultiply(v33, *(unsigned __int8 *)(**((_QWORD **)this->data.__begin_ + 2 * j) + v35));
              v37 = **((_QWORD **)this->data.__begin_ + 2 * k);
              *(_BYTE *)(v37 + v35++) ^= v36;
            }
            while ( cols != v35 );
          }
        }
      }
    }
  }
  return 0;
}
