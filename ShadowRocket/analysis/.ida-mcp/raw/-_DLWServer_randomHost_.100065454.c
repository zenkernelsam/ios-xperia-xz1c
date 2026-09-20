// -[DLWServer randomHost] @ 0x100065454
id __cdecl -[DLWServer randomHost](DLWServer *self, SEL a2)
{
  NSUInteger v3; // x8
  NSArray *randomHosts; // x0
  NSString *v5; // x0
  NSString *v6; // x20
  NSString *v7; // x0
  NSString *v8; // x19

  if ( -[NSArray count](self->_randomHosts, "count") )
  {
    v3 = -[NSArray count](self->_randomHosts, "count");
    randomHosts = self->_randomHosts;
    if ( v3 == 1 )
      v5 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSArray firstObject](randomHosts, "firstObject"));
    else
      v5 = (NSString *)objc_retainAutoreleasedReturnValue(
                         -[NSArray objectAtIndexedSubscript:](
                           self->_randomHosts,
                           "objectAtIndexedSubscript:",
                           arc4random_uniform((uint32_t)-[NSArray count](randomHosts, "count"))));
    v8 = v5;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](self, "peer"));
    if ( -[NSString length](v6, "length") )
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](self, "peer"));
    else
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    v8 = v7;
    objc_release(v6);
  }
  return objc_autoreleaseReturnValue(v8);
}
