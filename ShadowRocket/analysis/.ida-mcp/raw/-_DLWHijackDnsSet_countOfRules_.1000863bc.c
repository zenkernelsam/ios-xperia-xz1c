// -[DLWHijackDnsSet countOfRules] @ 0x1000863bc
bool __cdecl -[DLWHijackDnsSet countOfRules](DLWHijackDnsSet *self, SEL a2)
{
  void *v3; // x20

  v3 = -[NSMutableIndexSet count](self->_set, "count");
  return (char *)-[NSMutableDictionary count](self->_map, "count") + (_QWORD)v3 != 0;
}
