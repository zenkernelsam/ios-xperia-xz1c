// -[DLWXHTTP1Socket maybeDequeueWrite] @ 0x1000c870c
void __cdecl -[DLWXHTTP1Socket maybeDequeueWrite](DLWXHTTP1Socket *self, SEL a2)
{
  id v3; // x20
  DLWDispatchTimer *v4; // x21

  if ( -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
    -[DLWXHTTP1Socket doWriteData:](self, "doWriteData:", v3);
    if ( -[NSMutableArray count](self->writeQueue, "count") )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket timer](self, "timer"));
      -[DLWDispatchTimer startAfter:](
        v4,
        "startAfter:",
        1000000LL * -[DLWXHTTPSocket scMinPostsIntervalMs](self, "scMinPostsIntervalMs"));
      objc_release(v4);
    }
    objc_release(v3);
  }
}
