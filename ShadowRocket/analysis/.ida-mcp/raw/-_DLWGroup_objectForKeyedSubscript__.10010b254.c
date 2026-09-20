// -[DLWGroup objectForKeyedSubscript:] @ 0x10010b254
// attributes: thunk
id __cdecl -[DLWGroup objectForKeyedSubscript:](DLWGroup *self, SEL a2, id a3)
{
  return -[DLWGroup valueForKey:](self, "valueForKey:", a3);
}
