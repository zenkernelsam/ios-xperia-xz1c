// __ZN13inversionTree20InsertInvertedMatrixERNSt3__16vectorIiNS0_9allocatorIiEEEER6matrixi @ 0x1003f81e0
__int64 __fastcall inversionTree::InsertInvertedMatrix(__int64 a1, _QWORD *a2, matrix *this, __int64 a4)
{
  if ( a2[1] == *a2 )
    return 0xFFFFFFFFLL;
  if ( !(unsigned int)matrix::IsSquare(this) )
    return 4294967294LL;
  inversionNode::insertInvertedMatrix(a1, a2, this, a4, 0);
  return 0;
}
