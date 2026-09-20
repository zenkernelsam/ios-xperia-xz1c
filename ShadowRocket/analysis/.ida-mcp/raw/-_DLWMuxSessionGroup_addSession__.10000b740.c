// -[DLWMuxSessionGroup addSession:] @ 0x10000b740 size=0xc0
void __cdecl -[DLWMuxSessionGroup addSession:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  DLWMuxSession *v6; // x0
  NSNumber *session; // x21
  __int64 v8; // x21
  GCDLinkedMap *map; // x22

  v4 = objc_retain(a3);
  v5 = v4;
  if ( self->_isSingleMode )
  {
    v6 = (DLWMuxSession *)objc_retain(v4);
    session = (NSNumber *)self->_session;
    self->_session = v6;
  }
  else
  {
    v8 = -[DLWMuxSessionGroup groupId](self, "groupId");
    -[DLWMuxSessionGroup setGroupId:](self, "setGroupId:", (unsigned int)(v8 + 1));
    objc_msgSend(v5, "setGroupId:", v8);
    map = self->_map;
    session = objc_retainAutoreleasedReturnValue(
                +[NSNumber numberWithUnsignedInt:](
                  &OBJC_CLASS___NSNumber,
                  "numberWithUnsignedInt:",
                  objc_msgSend(v5, "groupId")));
    -[GCDLinkedMap setObject:forKey:tail:](map, "setObject:forKey:tail:", v5, session, self->_isPoolMode);
  }
  objc_release(session);
  objc_release(v5);
}