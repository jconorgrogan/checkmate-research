bool promote(Position y,int missing){
    int file=(y.pieces(BLACK,ROOK)&bit(A3))?0:1;
    int r=A3+file,top=A8+file;
    Move wait(H8,H7);
    Line rev={Move(top,r),Move(top-8,r),Move(top^1,top),Move(top,top-8),wait,Move(top-8,top,QUEEN)};
    for(int z=top-8;z>r;z-=8){
        wait=back(wait);rev.push_back(wait);rev.emplace_back(z-8,z);
    }
    if(file){rev.push_back(back(wait));rev.emplace_back(A2,B3);}
    auto p=y;
    for(auto m:rev){
        bool ok=reverseEdges(p,ANY,[&](const Arc& a){
            if(a.m!=m||a.two|| (m==rev.front()&&!(a.p.pieces(WHITE,QUEEN)&bit(r)))||
               (m==Move(A2,B3)&&!(a.p.pieces(BLACK,KNIGHT)&bit(B3)))||
               (m!=rev.front()&&m!=Move(A2,B3)&&a.p.has_piece(m.to)))return false;
            p=a.p;return true;
        });
        if(!ok){cout<<"FAIL "<<m.to_uci()<<" "<<p.fen4()<<endl;return false;}
        int bits=lookup(p);
        if(bits)cout<<"bits "<<bits<<" "<<p.fen4()<<endl;
        if(bits&missing)return true;
    }
    cout<<"end "<<p.fen4()<<endl;return false;
}
