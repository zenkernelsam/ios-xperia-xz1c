// __ZN13inversionTree17GetInvertedMatrixERNSt3__16vectorIiNS0_9allocatorIiEEEE @ 0x1003f8020
__int64 __usercall inversionTree::GetInvertedMatrix@<X0>(__int64 a1@<X0>, _QWORD *a2@<X1>, _QWORD *a3@<X8>)
{
  __int64 result; // x0

  if ( a2[1] != *a2 )
    return inversionNode::getInvertedMatrix(a1);
  *a3 = 0;
  a3[1] = 0;
  a3[2] = 0;
  result = sub_1003F570C(a3);
  a3[3] = *(_QWORD *)(a1 + 24);
  return result;
}
