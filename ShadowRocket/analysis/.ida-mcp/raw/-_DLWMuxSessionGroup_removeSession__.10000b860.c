// -[DLWMuxSessionGroup removeSession:] @ 0x10000b860 size=0x94
void __cdecl -[DLWMuxSessionGroup removeSession:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  NSNumber *v4; // x0
  NSNumber *v5; // x19
  NSNumber *session; // x20
  GCDLinkedMap *map; // x21

  v4 = (NSNumber *)objc_retain(a3);
  v5 = v4;
  if ( !self->_isSingleMode )
  {
    map = self->_map;
    session = objc_retainAutoreleasedReturnValue(
                +[NSNumber numberWithUnsignedInt:](
                  &OBJC_CLASS___NSNumber,
                  "numberWithUnsignedInt:",
                  -[NSNumber groupId](v4, "groupId")));
    -[GCDLinkedMap removeObjectForKey:](map, "removeObjectForKey:", session);
    goto LABEL_5;
  }
  session = (NSNumber *)self->_session;
  if ( session == v4 )
  {
    self->_session = 0;
LABEL_5:
    objc_release(session);
  }
  objc_release(v5);
}