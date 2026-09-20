// -[DLWServer muxForward] @ 0x100061650
id __cdecl -[DLWServer muxForward](DLWServer *self, SEL a2)
{
  id v3; // x0

  if ( -[DLWServer supportsL3](self, "supportsL3") )
    v3 = 0;
  else
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer forwardAllowingMux:](self, "forwardAllowingMux:", 1));
  return objc_autoreleaseReturnValue(v3);
}
