// __ZN6matrix9SubMatrixEiiii @ 0x1003f8b98
void __usercall matrix::SubMatrix(
        matrix *this@<X0>,
        int a2@<W1>,
        int a3@<W2>,
        int a4@<W3>,
        int a5@<W4>,
        _QWORD *a6@<X8>)
{
  __int64 v12; // x11
  __int64 v13; // x13

  matrix::newMatrix((matrix *)(unsigned int)(a4 - a2), a5 - a3, (__int64)a6);
  if ( a4 > a2 )
  {
    v12 = a2;
    do
    {
      if ( a5 > a3 )
      {
        v13 = 0;
        do
        {
          *(_BYTE *)(**(_QWORD **)(*a6 + 16 * (v12 - a2)) + v13) = *(_BYTE *)(**((_QWORD **)this->data.__begin_ + 2 * v12)
                                                                            + a3
                                                                            + v13);
          ++v13;
        }
        while ( a3 - (__int64)a5 + v13 );
      }
      ++v12;
    }
    while ( v12 != a4 );
  }
}
