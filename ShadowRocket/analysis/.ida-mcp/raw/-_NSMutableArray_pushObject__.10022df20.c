// -[NSMutableArray pushObject:] @ 0x10022df20
void __cdecl -[NSMutableArray pushObject:](NSMutableArray *self, SEL a2, id a3)
{
  if ( a3 )
    -[NSMutableArray insertObject:atIndex:](self, "insertObject:atIndex:", a3, 0);
}
