// __ZN6matrix11vandermondeEii @ 0x1003f8fd4
void __usercall matrix::vandermonde(matrix *this@<X0>, int a2@<W1>, _QWORD *a3@<X8>)
{
  int v4; // w21
  __int64 i; // x22
  __int64 v7; // x24

  v4 = (int)this;
  matrix::newMatrix(this, a2, (__int64)a3);
  if ( v4 >= 1 )
  {
    for ( i = 0; i != v4; ++i )
    {
      if ( a2 >= 1 )
      {
        v7 = 0;
        do
        {
          *(_BYTE *)(**(_QWORD **)(*a3 + 16 * i) + v7) = galExp((unsigned __int8)i, (unsigned __int8)v7);
          ++v7;
        }
        while ( a2 != v7 );
      }
    }
  }
}
