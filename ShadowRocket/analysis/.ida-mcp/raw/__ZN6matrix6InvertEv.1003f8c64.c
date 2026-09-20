// __ZN6matrix6InvertEv @ 0x1003f8c64
__int64 __usercall matrix::Invert@<X0>(matrix *this@<X0>, __int64 a2@<X8>)
{
  __int64 result; // x0
  void *v5; // x8
  __int128 v6; // [xsp+0h] [xbp-70h] BYREF
  void *v7; // [xsp+10h] [xbp-60h]
  __int64 v8; // [xsp+18h] [xbp-58h]
  matrix v9; // [xsp+20h] [xbp-50h] BYREF
  __int128 *v10; // [xsp+48h] [xbp-28h] BYREF

  result = (unsigned int)this->rows;
  if ( (_DWORD)result == this->cols )
  {
    matrix::identityMatrix((__int64 *)&v9, (matrix *)result);
    matrix::Augment(this, &v9, &v6);
    sub_100171190(&v9);
    *(_OWORD *)&v9.data.__begin_ = v6;
    v5 = v7;
    v7 = 0;
    v6 = 0u;
    v9.data.var0.__cap_ = v5;
    *(_QWORD *)&v9.rows = v8;
    v10 = &v6;
    sub_100171244(&v10);
    if ( (unsigned int)matrix::gaussianElimination(&v9) )
    {
      *(_OWORD *)a2 = 0u;
      *(_OWORD *)(a2 + 16) = 0u;
    }
    else
    {
      matrix::SubMatrix(&v9, 0, this->rows, this->rows, 2 * this->rows, (_QWORD *)a2);
    }
    *(_QWORD *)&v6 = &v9;
    return sub_100171244(&v6);
  }
  else
  {
    *(_OWORD *)a2 = 0u;
    *(_OWORD *)(a2 + 16) = 0u;
  }
  return result;
}
