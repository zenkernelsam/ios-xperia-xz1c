// -[DLWGroup setObject:forKeyedSubscript:] @ 0x10010b264
void __cdecl -[DLWGroup setObject:forKeyedSubscript:](DLWGroup *self, SEL a2, id a3, id a4)
{
  if ( a3 )
    -[DLWGroup setValue:forKey:](self, "setValue:forKey:", a3, a4);
}
