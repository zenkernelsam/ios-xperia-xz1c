// -[DLWTailscaleSocket selectExitNodeIfNeededWithNetmap:] @ 0x10012f39c
bool __cdecl -[DLWTailscaleSocket selectExitNodeIfNeededWithNetmap:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  tailscale_client *tc; // x0
  _BYTE *selected_exit_node_id; // x20
  NSString *v7; // x22
  NSUInteger v8; // x23
  NSString *v9; // x0
  NSString *resolvedExitNodeID; // x8
  NSString *v12; // x21
  const __CFString *v13; // x22
  const $69DBF73A454DE97B11931B7142F05D42 *v14; // x0
  NSString *v15; // x0
  __int64 exit_node_peer; // x0
  NSString *v17; // x0
  NSString *v18; // x8
  const $69DBF73A454DE97B11931B7142F05D42 *v19; // x0
  DLWLogger *v20; // x20

  if ( !a3 )
    goto LABEL_7;
  tc = self->_tc;
  if ( !tc )
    goto LABEL_7;
  selected_exit_node_id = (_BYTE *)tailscale_client_get_selected_exit_node_id(tc, a2);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
  v8 = -[NSString length](v7, "length");
  objc_release(v7);
  if ( v8 )
  {
    if ( selected_exit_node_id && *selected_exit_node_id )
    {
LABEL_6:
      v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", selected_exit_node_id));
      resolvedExitNodeID = self->_resolvedExitNodeID;
      self->_resolvedExitNodeID = v9;
      objc_release(resolvedExitNodeID);
LABEL_7:
      -[DLWTailscaleSocket updateExitNodeRoutingReady](self, "updateExitNodeRoutingReady");
LABEL_8:
      LOBYTE(selected_exit_node_id) = 0;
      return (char)selected_exit_node_id;
    }
    v12 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket resolvedExitNodeStableID](self, "resolvedExitNodeStableID"));
    LOBYTE(selected_exit_node_id) = 0;
  }
  else
  {
    if ( selected_exit_node_id )
    {
      if ( *selected_exit_node_id )
      {
        v14 = -[DLWTailscaleSocket peerInNetmap:stableID:](self, "peerInNetmap:stableID:", a3, selected_exit_node_id);
        if ( v14 && v14->var19 )
          goto LABEL_6;
        tailscale_client_clear_exit_node(self->_tc);
        v15 = self->_resolvedExitNodeID;
        self->_resolvedExitNodeID = 0;
        objc_release(v15);
        LOBYTE(selected_exit_node_id) = 1;
      }
      else
      {
        LOBYTE(selected_exit_node_id) = 0;
      }
    }
    exit_node_peer = tailscale_client_get_exit_node_peer(self->_tc);
    if ( exit_node_peer && *(_BYTE *)(exit_node_peer + 8) )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", exit_node_peer + 8));
      v18 = self->_resolvedExitNodeID;
      self->_resolvedExitNodeID = v17;
      objc_release(v18);
      -[DLWTailscaleSocket updateExitNodeRoutingReady](self, "updateExitNodeRoutingReady");
      return (char)selected_exit_node_id;
    }
    v19 = -[DLWTailscaleSocket firstExitNodePeerInNetmap:](self, "firstExitNodePeerInNetmap:", a3);
    if ( v19 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v19->var1));
      v13 = CFSTR("auto-selected");
      goto LABEL_23;
    }
    v12 = 0;
  }
  v13 = CFSTR("selected");
LABEL_23:
  if ( !-[NSString length](v12, "length")
    || -[NSString length](self->_resolvedExitNodeID, "length")
    && -[NSString isEqualToString:](self->_resolvedExitNodeID, "isEqualToString:", v12) )
  {
    -[DLWTailscaleSocket updateExitNodeRoutingReady](self, "updateExitNodeRoutingReady");
    objc_release(v12);
    return (char)selected_exit_node_id;
  }
  if ( (tailscale_client_select_exit_node(
          self->_tc,
          -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String"),
          1)
      & 1) == 0 )
  {
    -[DLWTailscaleSocket updateExitNodeRoutingReady](self, "updateExitNodeRoutingReady");
    objc_release(v12);
    goto LABEL_8;
  }
  objc_storeStrong((id *)&self->_resolvedExitNodeID, v12);
  if ( byte_100804E10 == 1 )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v20, "log:format:", 2, CFSTR("tailscale: %@ exit node %@"), v13, v12);
    objc_release(v20);
  }
  -[DLWTailscaleSocket updateExitNodeRoutingReady](self, "updateExitNodeRoutingReady");
  objc_release(v12);
  LOBYTE(selected_exit_node_id) = 1;
  return (char)selected_exit_node_id;
}
