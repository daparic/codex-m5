#include <bits/stdc++.h>
using namespace std;

struct Move {
    int from, to; // 0..63
    char promo;   // 'q','r','b','n' for promotion, 0 otherwise (use lowercase for output then adapt)
};

struct Position {
    array<char, 64> board{}; // '.' empty, white uppercase, black lowercase
    bool whiteToMove = true;
};

static const int MATE_SCORE = 10000;

int file_of(int sq){ return sq % 8; }
int rank_of(int sq){ return sq / 8; }

bool is_white(char p){ return p >= 'A' && p <= 'Z'; }
bool is_black(char p){ return p >= 'a' && p <= 'z'; }

string square_to_coord(int sq){
    string s;
    s += char('a' + file_of(sq));
    s += char('1' + rank_of(sq));
    return s;
}

Position parse_fen(const string &fen){
    Position pos;
    pos.board.fill('.');
    int r = 7, f = 0;
    int i = 0;
    // piece placement
    while (i < (int)fen.size() && fen[i] != ' ') {
        char c = fen[i++];
        if (c == '/') { r--; f = 0; continue; }
        if (c >= '1' && c <= '8') {
            int empty = c - '0';
            for(int k=0;k<empty;k++) {
                pos.board[r*8 + f] = '.';
                f++;
            }
        } else {
            pos.board[r*8 + f] = c;
            f++;
        }
    }
    // side to move
    while (i < (int)fen.size() && fen[i] == ' ') i++;
    if (i < (int)fen.size()) {
        pos.whiteToMove = (fen[i] == 'w');
    }
    return pos;
}

bool on_board(int r,int f){ return r>=0 && r<8 && f>=0 && f<8; }

bool is_square_attacked(const Position &pos, int sq, bool byWhite){
    int r = rank_of(sq), f = file_of(sq);
    // pawns
    int pr = byWhite ? r-1 : r+1;
    if (pr >=0 && pr < 8) {
        int pf1 = f-1, pf2 = f+1;
        if (pf1 >=0 && pf1 < 8) {
            char p = pos.board[pr*8 + pf1];
            if (byWhite ? p=='P' : p=='p') return true;
        }
        if (pf2 >=0 && pf2 < 8) {
            char p = pos.board[pr*8 + pf2];
            if (byWhite ? p=='P' : p=='p') return true;
        }
    }
    // knights
    static const int kdr[8] = {2,2,1,1,-1,-1,-2,-2};
    static const int kdf[8] = {1,-1,2,-2,2,-2,1,-1};
    for(int i=0;i<8;i++){
        int nr=r+kdr[i], nf=f+kdf[i];
        if (!on_board(nr,nf)) continue;
        char p = pos.board[nr*8+nf];
        if (byWhite ? p=='N' : p=='n') return true;
    }
    // bishops/queens (diagonals)
    static const int bdr[4] = {1,1,-1,-1};
    static const int bdf[4] = {1,-1,1,-1};
    for(int d=0; d<4; d++){
        int nr=r+bdr[d], nf=f+bdf[d];
        while (on_board(nr,nf)) {
            char p = pos.board[nr*8+nf];
            if (p != '.') {
                if (byWhite ? (p=='B' || p=='Q') : (p=='b' || p=='q')) return true;
                break;
            }
            nr += bdr[d]; nf += bdf[d];
        }
    }
    // rooks/queens (orthogonal)
    static const int rdr[4] = {1,-1,0,0};
    static const int rdf[4] = {0,0,1,-1};
    for(int d=0; d<4; d++){
        int nr=r+rdr[d], nf=f+rdf[d];
        while (on_board(nr,nf)) {
            char p = pos.board[nr*8+nf];
            if (p != '.') {
                if (byWhite ? (p=='R' || p=='Q') : (p=='r' || p=='q')) return true;
                break;
            }
            nr += rdr[d]; nf += rdf[d];
        }
    }
    // kings
    for(int dr=-1; dr<=1; dr++){
        for(int df=-1; df<=1; df++){
            if (dr==0 && df==0) continue;
            int nr=r+dr, nf=f+df;
            if (!on_board(nr,nf)) continue;
            char p = pos.board[nr*8+nf];
            if (byWhite ? p=='K' : p=='k') return true;
        }
    }
    return false;
}

int find_king(const Position &pos, bool white){
    char k = white ? 'K' : 'k';
    for(int i=0;i<64;i++) if (pos.board[i]==k) return i;
    return -1;
}

vector<Move> generate_pseudo_moves(const Position &pos){
    vector<Move> moves;
    bool white = pos.whiteToMove;
    for(int sq=0; sq<64; sq++){
        char p = pos.board[sq];
        if (p=='.') continue;
        if (white != is_white(p)) continue;
        int r = rank_of(sq), f = file_of(sq);
        if (p=='P' || p=='p'){
            int dir = white ? 1 : -1;
            int startRank = white ? 1 : 6;
            int promoRank = white ? 6 : 1;
            int nextR = r + dir;
            if (on_board(nextR, f) && pos.board[nextR*8+f]=='.'){
                if (r == promoRank) {
                    for(char pr: {'q','r','b','n'}) moves.push_back({sq, nextR*8+f, pr});
                } else {
                    moves.push_back({sq, nextR*8+f, 0});
                    if (r == startRank) {
                        int twoR = r + 2*dir;
                        if (on_board(twoR,f) && pos.board[twoR*8+f]=='.') moves.push_back({sq, twoR*8+f, 0});
                    }
                }
            }
            // captures
            for(int df : {-1, 1}){
                int nf = f + df;
                if (!on_board(nextR, nf)) continue;
                char tp = pos.board[nextR*8+nf];
                if (tp=='.') continue;
                if (white ? is_black(tp) : is_white(tp)) {
                    if (r == promoRank) {
                        for(char pr: {'q','r','b','n'}) moves.push_back({sq, nextR*8+nf, pr});
                    } else {
                        moves.push_back({sq, nextR*8+nf, 0});
                    }
                }
            }
        } else if (p=='N' || p=='n'){
            static const int kdr[8] = {2,2,1,1,-1,-1,-2,-2};
            static const int kdf[8] = {1,-1,2,-2,2,-2,1,-1};
            for(int i=0;i<8;i++){
                int nr=r+kdr[i], nf=f+kdf[i];
                if (!on_board(nr,nf)) continue;
                char tp = pos.board[nr*8+nf];
                if (tp=='.' || (white ? is_black(tp) : is_white(tp))) moves.push_back({sq, nr*8+nf, 0});
            }
        } else if (p=='B' || p=='b' || p=='R' || p=='r' || p=='Q' || p=='q'){
            vector<pair<int,int>> dirs;
            if (p=='B' || p=='b') dirs = {{1,1},{1,-1},{-1,1},{-1,-1}};
            if (p=='R' || p=='r') dirs = {{1,0},{-1,0},{0,1},{0,-1}};
            if (p=='Q' || p=='q') dirs = {{1,1},{1,-1},{-1,1},{-1,-1},{1,0},{-1,0},{0,1},{0,-1}};
            for(auto [dr,df]: dirs){
                int nr=r+dr, nf=f+df;
                while (on_board(nr,nf)){
                    char tp = pos.board[nr*8+nf];
                    if (tp=='.') {
                        moves.push_back({sq, nr*8+nf, 0});
                    } else {
                        if (white ? is_black(tp) : is_white(tp)) moves.push_back({sq, nr*8+nf, 0});
                        break;
                    }
                    nr+=dr; nf+=df;
                }
            }
        } else if (p=='K' || p=='k'){
            for(int dr=-1; dr<=1; dr++){
                for(int df=-1; df<=1; df++){
                    if (dr==0 && df==0) continue;
                    int nr=r+dr, nf=f+df;
                    if (!on_board(nr,nf)) continue;
                    char tp = pos.board[nr*8+nf];
                    if (tp=='.' || (white ? is_black(tp) : is_white(tp))) moves.push_back({sq, nr*8+nf, 0});
                }
            }
        }
    }
    return moves;
}

Position make_move(const Position &pos, const Move &m){
    Position npos = pos;
    char p = npos.board[m.from];
    npos.board[m.from] = '.';
    if (m.promo && (p=='P' || p=='p')) {
        char promoted = m.promo;
        if (is_white(p)) promoted = toupper(promoted);
        npos.board[m.to] = promoted;
    } else {
        npos.board[m.to] = p;
    }
    npos.whiteToMove = !pos.whiteToMove;
    return npos;
}

vector<Move> generate_legal_moves(const Position &pos){
    vector<Move> res;
    auto moves = generate_pseudo_moves(pos);
    bool white = pos.whiteToMove;
    for (auto &m : moves) {
        Position npos = make_move(pos, m);
        int ksq = find_king(npos, white);
        if (ksq == -1) continue;
        if (!is_square_attacked(npos, ksq, !white)) res.push_back(m);
    }
    return res;
}

struct SearchResult {
    int score;
    vector<Move> line;
};

SearchResult negamax(const Position &pos, int depth, int ply, int alpha, int beta){
    auto legal = generate_legal_moves(pos);
    bool white = pos.whiteToMove;
    if (legal.empty()) {
        int ksq = find_king(pos, white);
        bool inCheck = (ksq != -1) && is_square_attacked(pos, ksq, !white);
        if (inCheck) return {-MATE_SCORE + ply, {}}; // checkmated
        return {0, {}}; // stalemate
    }
    if (depth == 0) return {0, {}};

    SearchResult best{ -MATE_SCORE, {} };
    for (auto &m : legal) {
        Position npos = make_move(pos, m);
        SearchResult child = negamax(npos, depth-1, ply+1, -beta, -alpha);
        int score = -child.score;
        if (score > best.score) {
            best.score = score;
            best.line = child.line;
            best.line.insert(best.line.begin(), m);
        }
        alpha = max(alpha, score);
        if (alpha >= beta) break;
    }
    return best;
}

string move_to_uci(const Move &m){
    string s = square_to_coord(m.from) + square_to_coord(m.to);
    if (m.promo) s += (char)tolower(m.promo);
    return s;
}

int main(){
    string fen = "8/7p/2Rpp3/3Nk2p/5N1P/6P1/8/1Q2K3 w - - 0 1";
    Position pos = parse_fen(fen);
    int depth = 6; // 3 moves for white = 6 ply
    SearchResult result = negamax(pos, depth, 0, -MATE_SCORE, MATE_SCORE);

    if (result.score >= MATE_SCORE - 5) {
        cout << "Mate in 3 found. Line (UCI):\n";
        int ply = 0;
        for (auto &m : result.line) {
            cout << move_to_uci(m);
            ply++;
            if (ply % 2 == 1) cout << "  ";
            else cout << "\n";
            if (ply >= 6) break;
        }
        if (ply % 2 == 1) cout << "\n";
    } else {
        cout << "No forced mate in 3 found (within depth 6).\n";
    }
    return 0;
}
