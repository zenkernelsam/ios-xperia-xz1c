// -[DLWMuxSessionGroup bringSessionToHead:] @ 0x10000b800 size=0x60
void __cdecl -[DLWMuxSessionGroup bringSessionToHead:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  GCDLinkedMap *map; // x19
  NSNumber *v4; // x20

  if ( !self->_isSingleMode )
  {
    map = self->_map;
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithUnsignedInt:](
             &OBJC_CLASS___NSNumber,
             "numberWithUnsignedInt:",
             objc_msgSend(a3, "groupId")));
    -[GCDLinkedMap bringKeyToHead:](map, "bringKeyToHead:", v4);
    objc_release(v4);
  }
}