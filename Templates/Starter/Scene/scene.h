// Replace this example in your film. Ashen supplies the geometry and timing helpers.
// Z points up. Colors are RGB in the range 0–255, with brighter values for lights.
const V jade = {24,83,85}, brass = {239,166,69}, enamel = {14,25,30};

void studio(int mode) {
    // A continuous sweep from the floor into the back wall.
    const V slate = {12,26,34};
    rect(-Y*5, X*12, Y*7, slate, MAT);
    auto corner=[](float a){return Y*(2+2*sinf(a))+Z*(2-2*cosf(a));};
    for (int j=0; j<48; ++j) {
        V p=corner(j*tau/192), q=corner((j+1)*tau/192);
        quad(p-X*12,p+X*12,q+X*12,q-X*12,slate,MAT);
    }
    rect(Y*4+Z*5, X*12, Z*3, slate, MAT);
    if (mode == 6) {
        // Off-camera light panels recorded in polished surfaces.
        rect(V{-3,-2,2}, Y*1.1f, Z*1.8f, V{440,585,648}, LIT);
        rect(V{3,-1,2}, Y*.65f, Z*2, V{642,389,155}, LIT);
        rect(V{0,0,4}, X*2, Y*.29f, V{594,513,386}, LIT);
    }
}

void gyroscope() {
    // Concentric rings interlock at the pivots of three nested rotation frames.
    const V center = Z*1.22f;
    disc(Z*.06f,Z,.74f,.12f,enamel,PAINT,112);
    disc(Z*.135f,Z,.70f,.035f,brass,BRUSH,112);
    disc(Z*.19f,Z,.65f,.077f,jade,PAINT,112);
    ring(Z*.226f,Z,.58f,.012f,brass,CHROME,96,10);
    for (int i=0; i<72; ++i) {
        Place tick(O,Z,tau*i/72);
        box(V{.51,0,.23},V{i%6?.047:.104,.009,.009},brass,BRUSH);
    }
    cyl(Z*.227f,Z*.375f,.2f,brass,BRUSH,72,.059f);
    Place outer(center,Z,.42f+.66f*sinf(tau*u));
    ring(O,Y,.842f,.041f,brass,CHROME,136,18);
    for (int side : {-1,1}) {
        disc(X*(side*.753f),X,.067f,.163f,alloy,BRUSH);
        disc(X*(side*.884f),X,.054f,.034f,brass,CHROME);
    }
    Place middle(O,X,tau*u+.74f);
    ring(O,Y,.65f,.05f,jade,PAINT,120,18);
    ring(O,Y,.58f,.01f,brass,CHROME,120,12);
    for (int side : {-1,1}) {
        disc(Z*(side*.542f),Z,.046f,.199f,brass,BRUSH);
        disc(Z*(side*.63f),Z,.065f,.069f,alloy,CHROME);
    }
    Place inner(O,Z,1.14f-2*tau*u);
    ring(O,Y,.428f,.028f,brass,CHROME,100,14);
    disc(O,X,.024f,.858f,alloy,BRUSH);
    ball(O,V{.212,.212,.212},V{267,161,65},LIT,64);
    ring(O,X,.268f,.011f,brass,CHROME,80,10);
    ball(Z*.43f,V{.063,.063,.063},brass,CHROME,26);
}

void compose(int mode) {
    studio(mode);
    if (mode==6) return;  // Capture the empty studio for reflections.
    gyroscope();
    float arc=.31f*cosf(tau*u);
    camera(V{arc*5,-5.7,2.14+.48*sinf(tau*u)}, Z*1.00f, 40, 4.5);
}
