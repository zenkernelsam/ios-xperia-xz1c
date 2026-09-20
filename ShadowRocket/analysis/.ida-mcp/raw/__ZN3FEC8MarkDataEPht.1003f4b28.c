// __ZN3FEC8MarkDataEPht @ 0x1003f4b28
FEC *__fastcall FEC::MarkData(FEC *this, unsigned __int8 *a2, __int16 a3)
{
  unsigned int next; // w8

  next = this->next;
  *(_DWORD *)a2 = next;
  *((_WORD *)a2 + 2) = 241;
  *((_WORD *)a2 + 3) = a3 + 2;
  this->next = next + 1;
  return this;
}
