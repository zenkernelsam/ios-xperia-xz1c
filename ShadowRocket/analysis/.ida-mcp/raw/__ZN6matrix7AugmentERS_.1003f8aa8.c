// __ZN6matrix7AugmentERS_ @ 0x1003f8aa8
void __usercall matrix::Augment(matrix *this@<X0>, matrix *a2@<X1>, _QWORD *a3@<X8>)
{
  __int64 v6; // x8
  __int64 cols; // x11
  __int64 v8; // x10
  __int64 v9; // x10

  matrix::newMatrix((matrix *)(unsigned int)this->rows, a2->cols + this->cols, (__int64)a3);
  if ( this->rows >= 1 )
  {
    v6 = 0;
    do
    {
      LODWORD(cols) = this->cols;
      if ( (int)cols >= 1 )
      {
        v8 = 0;
        do
        {
          *(_BYTE *)(**(_QWORD **)(*a3 + 16 * v6) + v8) = *(_BYTE *)(**((_QWORD **)this->data.__begin_ + 2 * v6) + v8);
          ++v8;
          cols = this->cols;
        }
        while ( v8 < cols );
      }
      if ( a2->cols >= 1 )
      {
        v9 = 0;
        cols = (int)cols;
        do
          *(_BYTE *)(**(_QWORD **)(*a3 + 16 * v6) + cols++) = *(_BYTE *)(**((_QWORD **)a2->data.__begin_ + 2 * v6) + v9++);
        while ( v9 < a2->cols );
      }
      ++v6;
    }
    while ( v6 < this->rows );
  }
}
