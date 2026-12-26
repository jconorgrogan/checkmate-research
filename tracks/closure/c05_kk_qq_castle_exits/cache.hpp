void cachePost(bool save){
    string path="out/post.bin";
    if(save){
        ofstream out(path,ios::binary);
        for(auto& [f,p]:post){
            U n=p.gaps.size();
            out.write((char*)&f,sizeof f);out.write((char*)&n,8);
            out.write((char*)p.gaps.data(),4*n);
        }
        assert(out);
    }else{
        ifstream in(path,ios::binary);Frame f;
        while(in.read((char*)&f,sizeof f)){
            U n;in.read((char*)&n,8);auto& p=post[f];p.complete=true;
            p.gaps.resize(n);in.read((char*)p.gaps.data(),4*n);assert(in);
        }
        assert(in.eof()&&post.size()==44*44*8);
    }
}
