// -[DLWHTTP2UpstreamConnection h1Simulator] @ 0x1000fbcf4
DLWHTTP2H1Simulator *__cdecl -[DLWHTTP2UpstreamConnection h1Simulator](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2H1Simulator *h1Simulator; // x0
  DLWHTTP2H1Simulator *v4; // x20
  OS_dispatch_queue *v5; // x21
  NSNumber *v6; // x22
  DLWHTTP2H1Simulator *v7; // x0
  DLWHTTP2H1Simulator *v8; // x8
  DLWServer *v9; // x20
  id v10; // x20

  h1Simulator = self->_h1Simulator;
  if ( !h1Simulator )
  {
    v4 = objc_alloc(&OBJC_CLASS___DLWHTTP2H1Simulator);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase queue](self, "queue"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
    v7 = -[DLWHTTP2H1Simulator initWithQueue:uuid:](v4, "initWithQueue:uuid:", v5, v6);
    v8 = self->_h1Simulator;
    self->_h1Simulator = v7;
    objc_release(v8);
    objc_release(v6);
    objc_release(v5);
    -[DLWHTTP2H1Simulator setDelegate:](self->_h1Simulator, "setDelegate:", self);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
    -[DLWHTTP2H1Simulator setServer:](self->_h1Simulator, "setServer:", v9);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase group](self, "group"));
    -[DLWHTTP2H1Simulator setGroup:](self->_h1Simulator, "setGroup:", v10);
    objc_release(v10);
    h1Simulator = self->_h1Simulator;
  }
  return objc_retainAutoreleaseReturnValue(h1Simulator);
}
