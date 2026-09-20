// -[DLWSocksBackend parseBuffer:length:state:] @ 0x10018df8c size=0xdc8
signed __int64 __cdecl -[DLWSocksBackend parseBuffer:length:state:](
        DLWSocksBackend *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        signed __int64 *a5)
{
  __int64 v5; // x27
  unsigned __int64 v6; // x20
  int *v9; // x21
  size_t v10; // x24
  unsigned int v11; // w0
  size_t v12; // x24
  sockaddr *sockaddr; // x0
  char *v14; // x0
  DLWSocksBackend *v15; // x0
  __int64 v16; // x2
  __int64 v17; // x25
  _BYTE *v18; // x8
  __int64 v19; // x25
  objc_class *v20; // x0
  __int64 v21; // x28
  __int64 v22; // x27
  __int64 v23; // x8
  int v24; // w10
  __int64 v25; // x9
  unsigned __int8 v26; // w26
  __int64 v27; // x11
  __int64 v28; // x25
  __int64 v29; // x8
  __int64 v30; // x26
  void *v31; // x0
  sockaddr *v32; // x25
  DLWSocksBackend *v33; // x0
  __int64 v34; // x2
  unsigned __int8 v35; // w9
  int v36; // w8
  DLWServer *v37; // x24
  NSString *v38; // x25
  int *v39; // x28
  __int64 v40; // x21
  DLWServer *v41; // x26
  NSString *v42; // x27
  NSUInteger v43; // x23
  __int64 v44; // x24
  __int64 v45; // x2
  DLWSocksBackend *v46; // x0
  __int64 v47; // x2
  DLWLogger *v48; // x24
  DLWServer *v49; // x25
  NSString *v50; // x26
  DLWLogger *v51; // x20
  DLWServer *v52; // x19
  NSString *v53; // x0
  NSString *v54; // x21
  NSString *v55; // x0
  const char *v56; // x8
  DLWLogger *v58; // x20
  DLWServer *v59; // x21
  NSString *v60; // x22
  __int64 v61; // [xsp+8h] [xbp-68h]
  size_t v62; // [xsp+8h] [xbp-68h]
  __int64 v63; // [xsp+10h] [xbp-60h]

  v6 = a4;
  if ( !a4 )
    return v6;
  v9 = &OBJC_IVAR___DLWHysteriaBackend_length;
  while ( 2 )
  {
    v10 = *(unsigned __int8 *)a3;
    switch ( -[DLWSocksBackend state](self, "state") )
    {
      case 0:
        if ( (_DWORD)v10 == 5 )
        {
          v15 = self;
          v16 = 1;
          goto LABEL_86;
        }
        if ( byte_100804E10 != 1 )
          return -1;
        v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
        -[DLWLogger log:format:](
          v51,
          "log:format:",
          3,
          CFSTR("backend socks5 <%@> invalid version => %u"),
          v54,
          v10,
          v63);
        goto LABEL_142;
      case 1:
        if ( (_DWORD)v10 == 3 )
        {
          v37 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v38 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v37, "user"));
          if ( -[NSString length](v38, "length") )
          {
            v39 = v9;
            v40 = v5;
            v41 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v42 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v41, "password"));
            v43 = -[NSString length](v42, "length");
            objc_release(v42);
            objc_release(v41);
            objc_release(v38);
            objc_release(v37);
            if ( !v43 )
              goto LABEL_136;
            -[DLWSocksBackend setState:](self, "setState:", 7);
            -[DLWSocksBackend socksChapAuth](self, "socksChapAuth");
            v5 = v40;
            v9 = v39;
            goto LABEL_87;
          }
          objc_release(v38);
          objc_release(v37);
LABEL_136:
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> require user pass => %u"),
            v54,
            3,
            v63);
          goto LABEL_142;
        }
        if ( (_DWORD)v10 == 2 )
        {
          -[DLWSocksBackend setState:](self, "setState:", 2);
          -[DLWSocksBackend socksUserPassAuth](self, "socksUserPassAuth");
        }
        else
        {
          if ( (_DWORD)v10 )
          {
            if ( byte_100804E10 != 1 )
              return -1;
            v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
            -[DLWLogger log:format:](
              v51,
              "log:format:",
              3,
              CFSTR("backend socks5 <%@> invalid method => %u"),
              v54,
              v10,
              v63);
            goto LABEL_142;
          }
LABEL_45:
          -[DLWSocksBackend setState:](self, "setState:", 4);
          -[DLWSocksBackend socksConnect](self, "socksConnect");
        }
LABEL_87:
        ++a3;
        --v6;
LABEL_88:
        if ( !v6 )
          return v6;
        continue;
      case 2:
        if ( (_DWORD)v10 != 1 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid user or password => %u"),
            v54,
            v10,
            v63);
          goto LABEL_142;
        }
        v15 = self;
        v16 = 3;
        goto LABEL_86;
      case 3:
        if ( !(_DWORD)v10 )
          goto LABEL_45;
        if ( byte_100804E10 != 1 )
          return -1;
        v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v53 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
        v54 = v53;
        v62 = v10;
        goto LABEL_122;
      case 4:
        if ( (_DWORD)v10 != 5 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid version2 => %u"),
            v54,
            v10,
            v63);
          goto LABEL_142;
        }
        v15 = self;
        v16 = 5;
        goto LABEL_86;
      case 5:
        if ( (_DWORD)v10 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v55 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          v54 = v55;
          if ( (unsigned int)v10 > 8 )
            v56 = "unknown";
          else
            v56 = off_1007E8620[v10];
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid status => %u => %s"),
            v55,
            v10,
            v56);
          goto LABEL_142;
        }
        v15 = self;
        v16 = 6;
        goto LABEL_86;
      case 6:
        if ( !(_DWORD)v10 )
          goto LABEL_58;
        if ( byte_100804E10 != 1 )
          return -1;
        v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
        -[DLWLogger log:format:](
          v51,
          "log:format:",
          3,
          CFSTR("backend socks5 <%@> invalid rsv value => %u"),
          v54,
          v10,
          v63);
        goto LABEL_142;
      case 7:
        if ( (_DWORD)v10 != 1 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid chap => %u"),
            v54,
            v10,
            v63);
          goto LABEL_142;
        }
        v15 = self;
        v16 = 8;
        goto LABEL_86;
      case 8:
        if ( !(_DWORD)v10 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v53 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          v54 = v53;
          v62 = 0;
LABEL_122:
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid status and connection must be closed => %u"),
            v53,
            v62,
            v63);
          goto LABEL_142;
        }
        v19 = v9[284];
        v20 = *(Class *)((char *)&self->super.super.isa + v19);
        if ( !v20 )
        {
          v20 = (objc_class *)calloc(1u, 0x10u);
          *(Class *)((char *)&self->super.super.isa + v19) = v20;
        }
        *(_BYTE *)v20 = v10;
        v15 = self;
        v16 = 9;
        goto LABEL_86;
      case 9:
        v17 = v9[284];
        if ( !**(_BYTE **)((char *)&self->super.super.isa + v17) )
          return -1;
        -[DLWSocksBackend setState:](self, "setState:", 10);
        v18 = *(Class *)((char *)&self->super.super.isa + v17);
        v18[1] = v10;
        --*v18;
        goto LABEL_87;
      case 0xA:
        v28 = v9[284];
        v29 = *(__int64 *)((char *)&self->super.super.isa + v28);
        *(_BYTE *)(v29 + 2) = v10;
        *(_BYTE *)(v29 + 3) = 0;
        -[DLWSocksBackend setState:](self, "setState:", 11);
        v30 = *(__int64 *)((char *)&self->super.super.isa + v28);
        v31 = *(void **)(v30 + 8);
        if ( v31 )
        {
          free(v31);
          (*(_QWORD **)((char *)&self->super.super.isa + v28))[1] = 0;
          v30 = *(__int64 *)((char *)&self->super.super.isa + v28);
        }
        if ( *(_BYTE *)(v30 + 1) == 3 )
          *(_QWORD *)(v30 + 8) = malloc(v10);
        goto LABEL_87;
      case 0xB:
        v21 = v5;
        v22 = v9[284];
        v23 = *(__int64 *)((char *)&self->super.super.isa + v22);
        v24 = *(unsigned __int8 *)(v23 + 2);
        v25 = *(unsigned __int8 *)(v23 + 3);
        if ( v6 >= (unsigned __int8)(v24 - v25) )
          v26 = v24 - v25;
        else
          v26 = v6;
        v27 = *(_QWORD *)(v23 + 8);
        if ( v27 )
        {
          memcpy((void *)(v27 + v25), a3, v26);
          v23 = *(__int64 *)((char *)&self->super.super.isa + v22);
          LOBYTE(v25) = *(_BYTE *)(v23 + 3);
          v24 = *(unsigned __int8 *)(v23 + 2);
        }
        v35 = v25 + v26;
        *(_BYTE *)(v23 + 3) = v35;
        a3 += v26;
        v6 -= v26;
        if ( v24 != v35 )
          goto LABEL_97;
        v36 = *(unsigned __int8 *)(v23 + 1);
        if ( v36 != 17 )
        {
          if ( v36 == 3 )
          {
            -[DLWSocksBackend socksChapHmacMD5](self, "socksChapHmacMD5");
            v46 = self;
            v47 = 7;
            goto LABEL_96;
          }
          if ( v36 )
          {
            if ( byte_100804E10 == 1 )
            {
              v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v49 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
              v50 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v49, "uuid"));
              -[DLWLogger log:format:](
                v48,
                "log:format:",
                3,
                CFSTR("backend socks5 <%@> chap att => %u"),
                v50,
                (*(unsigned __int8 **)((char *)&self->super.super.isa + v22))[1]);
              objc_release(v50);
              objc_release(v49);
              objc_release(v48);
            }
            v46 = self;
            v47 = 9;
LABEL_96:
            -[DLWSocksBackend setState:](v46, "setState:", v47);
LABEL_97:
            v5 = v21;
            if ( !v6 )
              return v6;
          }
          else
          {
            if ( (_DWORD)v10 )
            {
              if ( byte_100804E10 == 1 )
              {
                v58 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v59 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
                v60 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v59, "uuid"));
                -[DLWLogger log:format:](
                  v58,
                  "log:format:",
                  3,
                  CFSTR("backend socks5 <%@> chap error auth => %u"),
                  v60,
                  v10);
LABEL_149:
                objc_release(v60);
                objc_release(v59);
                objc_release(v58);
              }
              goto LABEL_150;
            }
            v5 = v21;
            -[DLWSocksBackend setState:](self, "setState:", 4);
            -[DLWSocksBackend socksChapFree](self, "socksChapFree");
            -[DLWSocksBackend socksConnect](self, "socksConnect");
            if ( !v6 )
              return v6;
          }
          continue;
        }
        if ( (_DWORD)v10 == 133 )
        {
          v5 = v21;
          v33 = self;
          v34 = 9;
LABEL_70:
          -[DLWSocksBackend setState:](v33, "setState:", v34);
          if ( !v6 )
            return v6;
          continue;
        }
        if ( byte_100804E10 == 1 )
        {
          v58 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v59 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v60 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v59, "uuid"));
          -[DLWLogger log:format:](
            v58,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> chap not supported => %u"),
            v60,
            v10);
          goto LABEL_149;
        }
LABEL_150:
        -[DLWSocksBackend socksChapFree](self, "socksChapFree");
        return -1;
      case 0xC:
        if ( (_DWORD)v10 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid udp rsv0 => %u"),
            v54,
            v10,
            v63);
          goto LABEL_142;
        }
        v15 = self;
        v16 = 13;
        goto LABEL_86;
      case 0xD:
        if ( (_DWORD)v10 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid udp rsv1 => %u"),
            v54,
            v10,
            v63);
          goto LABEL_142;
        }
        v15 = self;
        v16 = 14;
        goto LABEL_86;
      case 0xE:
        if ( (_DWORD)v10 )
        {
          if ( byte_100804E10 != 1 )
            return -1;
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
          -[DLWLogger log:format:](
            v51,
            "log:format:",
            3,
            CFSTR("backend socks5 <%@> invalid udp frag => %u"),
            v54,
            v10,
            v63);
          goto LABEL_142;
        }
LABEL_58:
        v15 = self;
        v16 = 15;
        goto LABEL_86;
      case 0xF:
        -[DLWSocksBackend setAddressType:](self, "setAddressType:", v10);
        switch ( (_DWORD)v10 )
        {
          case 1:
            v44 = 16;
            v45 = 4;
            break;
          case 4:
            v44 = 17;
            v45 = 16;
            break;
          case 3:
            -[DLWSocksBackend setState:](self, "setState:", 19);
            if ( -[DLWBackend isDatagram](self, "isDatagram") )
            {
              if ( byte_100804E10 != 1 )
                return -1;
              v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
              v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
              -[DLWLogger log:format:](
                v51,
                "log:format:",
                3,
                CFSTR("backend socks5 <%@> address type error => domain address"),
                v54,
                v61,
                v63);
              goto LABEL_142;
            }
            goto LABEL_87;
          default:
            if ( byte_100804E10 != 1 )
              return -1;
            v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v52 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v54 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v52, "uuid"));
            -[DLWLogger log:format:](
              v51,
              "log:format:",
              3,
              CFSTR("backend socks5 <%@> invalid address type => %u"),
              v54,
              v10,
              v63);
LABEL_142:
            objc_release(v54);
            objc_release(v52);
            objc_release(v51);
            return -1;
        }
        -[DLWSocksBackend setAddressLength:](self, "setAddressLength:", v45);
        v15 = self;
        v16 = v44;
LABEL_86:
        -[DLWSocksBackend setState:](v15, "setState:", v16);
        goto LABEL_87;
      case 0x10:
      case 0x11:
      case 0x12:
        v11 = -[DLWSocksBackend addressLength](self, "addressLength");
        if ( v6 >= v11 )
          v12 = v11;
        else
          v12 = v6;
        if ( !-[DLWBackend isDatagram](self, "isDatagram") || (-[DLWBackend flags](self, "flags") & 8) != 0 )
          goto LABEL_68;
        if ( -[DLWSocksBackend addressType](self, "addressType") == 1 )
        {
          sockaddr = self->sockaddr;
          if ( !sockaddr )
          {
            sockaddr = (sockaddr *)malloc(0x10u);
            self->sockaddr = sockaddr;
          }
          v14 = &sockaddr->sa_data[4 * (4 - v12) + 2];
        }
        else
        {
          if ( -[DLWSocksBackend addressType](self, "addressType") != 4 )
            goto LABEL_68;
          v32 = self->sockaddr;
          if ( !v32 )
          {
            v32 = (sockaddr *)malloc(0x1Cu);
            self->sockaddr = v32;
          }
          v14 = &v32[16LL - -[DLWSocksBackend addressLength](self, "addressLength")].sa_data[6];
        }
        memcpy(v14, a3, v12);
LABEL_68:
        a3 += v12;
        v6 -= v12;
        -[DLWSocksBackend setAddressLength:](
          self,
          "setAddressLength:",
          (unsigned __int8)(-[DLWSocksBackend addressLength](self, "addressLength") - v12));
        if ( -[DLWSocksBackend addressLength](self, "addressLength") )
          goto LABEL_88;
        v33 = self;
        v34 = 20;
        goto LABEL_70;
      case 0x13:
        -[DLWSocksBackend setAddressLength:](self, "setAddressLength:", v10);
        v15 = self;
        v16 = 18;
        goto LABEL_86;
      case 0x14:
        -[DLWSocksBackend setState:](self, "setState:", 21);
        if ( -[DLWBackend isDatagram](self, "isDatagram")
          && (-[DLWBackend flags](self, "flags") & 8) == 0
          && (-[DLWSocksBackend addressType](self, "addressType") == 1
           || -[DLWSocksBackend addressType](self, "addressType") == 4) )
        {
          self->sockaddr->sa_data[0] = v10;
        }
        goto LABEL_87;
      case 0x15:
        if ( -[DLWBackend isDatagram](self, "isDatagram") )
        {
          -[DLWSocksBackend setState:](self, "setState:", 12);
          if ( (-[DLWBackend flags](self, "flags") & 8) == 0 )
          {
            -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
            -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
            if ( -[DLWSocksBackend addressType](self, "addressType") == 1
              || -[DLWSocksBackend addressType](self, "addressType") == 4 )
            {
              self->sockaddr->sa_data[1] = v10;
            }
            *a5 = 8;
          }
        }
        else
        {
          *a5 = 4;
          -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
          -[DLWSocksBackend setState:](self, "setState:", 22);
        }
        return --v6;
      case 0x16:
        return v6;
      default:
        goto LABEL_88;
    }
  }
}