// __ZN6matrix14identityMatrixEi @ 0x1003f890c
void __usercall matrix::identityMatrix(__int64 *__return_ptr a1@<X8>, matrix *this@<X0>)
{
  int v2; // w20
  __int64 i; // x8

  v2 = (int)this;
  matrix::newMatrix(this, (int)this, (__int64)a1);
  if ( v2 >= 1 )
  {
    for ( i = 0; i != v2; ++i )
      *(_BYTE *)(**(_QWORD **)(*a1 + 16 * i) + i) = 1;
  }
}
