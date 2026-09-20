// __ZN6matrix8MultiplyERS_ @ 0x1003f8968
double __usercall matrix::Multiply@<D0>(matrix *this@<X0>, matrix *a2@<X1>, __int64 a3@<X8>)
{
  double result; // d0
  int v7; // w9
  __int64 v8; // x22
  __int64 v9; // x8
  __int64 v10; // x23
  __int64 v11; // x26
  __int64 v12; // x27
  int v13; // w25

  if ( this->cols == a2->rows )
  {
    matrix::newMatrix((matrix *)(unsigned int)this->rows, a2->cols, a3);
    v7 = *(_DWORD *)(a3 + 24);
    if ( v7 >= 1 )
    {
      v8 = 0;
      LODWORD(v9) = *(_DWORD *)(a3 + 28);
      do
      {
        if ( (int)v9 >= 1 )
        {
          v10 = 0;
          do
          {
            if ( this->cols < 1 )
            {
              LOBYTE(v13) = 0;
            }
            else
            {
              v11 = 0;
              v12 = 0;
              v13 = 0;
              do
              {
                v13 ^= galMultiply(
                         *(unsigned __int8 *)(**((_QWORD **)this->data.__begin_ + 2 * v8) + v12++),
                         *(unsigned __int8 *)(**(_QWORD **)((char *)a2->data.__begin_ + v11) + v10));
                v11 += 16;
              }
              while ( v12 < this->cols );
            }
            *(_BYTE *)(**(_QWORD **)(*(_QWORD *)a3 + 16 * v8) + v10++) = v13;
            v9 = *(int *)(a3 + 28);
          }
          while ( v10 < v9 );
          v7 = *(_DWORD *)(a3 + 24);
        }
        ++v8;
      }
      while ( v8 < v7 );
    }
  }
  else
  {
    *(_OWORD *)a3 = 0u;
    *(_OWORD *)(a3 + 16) = 0u;
    return 0.0;
  }
  return result;
}
