// __ZN3FEC7MarkFECEPh @ 0x1003f4b4c
FEC *__fastcall FEC::MarkFEC(FEC *this, unsigned __int8 *a2)
{
  unsigned int next; // w8
  unsigned int v3; // w8

  next = this->next;
  *(_DWORD *)a2 = next;
  *((_WORD *)a2 + 2) = 242;
  if ( next + 1 < this->paws )
    v3 = next + 1;
  else
    v3 = 0;
  this->next = v3;
  return this;
}
