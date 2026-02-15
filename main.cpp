#include <bits/stdc++.h>
using namespace std;

struct Move {
    int from, to; // 0..63
    char promo;   // 'q','r','b','n' for promotion, 0 otherwise (use lowercase for output then adapt)
};

struct Position {
    array<char, 64> board{}; // '.' empty, white uppercase, black lowercase
    bool whiteToMove = true;
    uint64_t hash = 0;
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

int piece_index(char p){
    switch (p) {
        case 'P': return 0;
        case 'N': return 1;
        case 'B': return 2;
        case 'R': return 3;
        case 'Q': return 4;
        case 'K': return 5;
        case 'p': return 6;
        case 'n': return 7;
        case 'b': return 8;
        case 'r': return 9;
        case 'q': return 10;
        case 'k': return 11;
        default: return -1;
    }
}

array<array<uint64_t, 64>, 12> zobrist;
uint64_t sideKey = 0;

void init_zobrist(){
    std::mt19937_64 rng(0xC0DE1234C0DE5678ULL);
    for (int p=0; p<12; p++) {
        for (int sq=0; sq<64; sq++) {
            zobrist[p][sq] = rng();
        }
    }
    sideKey = rng();
}

uint64_t compute_hash(const Position &pos){
    uint64_t h = 0;
    for (int sq=0; sq<64; sq++) {
        char p = pos.board[sq];
        if (p == '.') continue;
        int idx = piece_index(p);
        if (idx >= 0) h ^= zobrist[idx][sq];
    }
    if (!pos.whiteToMove) h ^= sideKey;
    return h;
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
    pos.hash = compute_hash(pos);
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
    char captured = npos.board[m.to];
    npos.board[m.from] = '.';
    if (m.promo && (p=='P' || p=='p')) {
        char promoted = m.promo;
        if (is_white(p)) promoted = toupper(promoted);
        npos.board[m.to] = promoted;
    } else {
        npos.board[m.to] = p;
    }
    npos.whiteToMove = !pos.whiteToMove;
    // update hash
    npos.hash = pos.hash;
    int pidx = piece_index(p);
    if (pidx >= 0) npos.hash ^= zobrist[pidx][m.from];
    if (captured != '.') {
        int cidx = piece_index(captured);
        if (cidx >= 0) npos.hash ^= zobrist[cidx][m.to];
    }
    char placed = npos.board[m.to];
    int placedIdx = piece_index(placed);
    if (placedIdx >= 0) npos.hash ^= zobrist[placedIdx][m.to];
    npos.hash ^= sideKey;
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

struct TTEntry {
    int depth = -1;
    int score = 0;
    char flag = 0; // 0 exact, 1 lower, 2 upper
    Move best{ -1, -1, 0 };
};

unordered_map<uint64_t, TTEntry> tt;

int to_tt_score(int score, int ply){
    if (score > MATE_SCORE/2) return score + ply;
    if (score < -MATE_SCORE/2) return score - ply;
    return score;
}

int from_tt_score(int score, int ply){
    if (score > MATE_SCORE/2) return score - ply;
    if (score < -MATE_SCORE/2) return score + ply;
    return score;
}

int piece_value(char p){
    switch (tolower(p)) {
        case 'p': return 100;
        case 'n': return 300;
        case 'b': return 320;
        case 'r': return 500;
        case 'q': return 900;
        case 'k': return 10000;
        default: return 0;
    }
}

bool move_gives_check(const Position &pos, const Move &m){
    Position npos = make_move(pos, m);
    bool side = npos.whiteToMove; // side to move after move
    int ksq = find_king(npos, side);
    if (ksq == -1) return false;
    return is_square_attacked(npos, ksq, !side);
}

int negamax(const Position &pos, int depth, int ply, int alpha, int beta){
    int alphaOrig = alpha;
    auto it = tt.find(pos.hash);
    if (it != tt.end() && it->second.depth >= depth) {
        int ttScore = from_tt_score(it->second.score, ply);
        if (it->second.flag == 0) return ttScore;
        if (it->second.flag == 1) alpha = max(alpha, ttScore);
        else if (it->second.flag == 2) beta = min(beta, ttScore);
        if (alpha >= beta) return ttScore;
    }

    auto legal = generate_legal_moves(pos);
    bool white = pos.whiteToMove;
    if (legal.empty()) {
        int ksq = find_king(pos, white);
        bool inCheck = (ksq != -1) && is_square_attacked(pos, ksq, !white);
        if (inCheck) return -MATE_SCORE + ply; // checkmated
        return 0; // stalemate
    }
    if (depth == 0) return 0;

    // Move ordering: TT move first, then captures/checks/promotions.
    vector<pair<int, Move>> ordered;
    ordered.reserve(legal.size());
    Move ttMove = (it != tt.end()) ? it->second.best : Move{-1,-1,0};
    for (auto &m : legal) {
        int score = 0;
        if (m.from == ttMove.from && m.to == ttMove.to && m.promo == ttMove.promo) score += 100000;
        char captured = pos.board[m.to];
        if (captured != '.') score += 10000 + piece_value(captured);
        if (m.promo) score += 9000;
        if (move_gives_check(pos, m)) score += 5000;
        ordered.push_back({-score, m});
    }
    sort(ordered.begin(), ordered.end(), [](const auto &a, const auto &b){ return a.first < b.first; });

    int bestScore = -MATE_SCORE;
    Move bestMove{ -1, -1, 0 };
    for (auto &entry : ordered) {
        const Move &m = entry.second;
        Position npos = make_move(pos, m);
        int score = -negamax(npos, depth-1, ply+1, -beta, -alpha);
        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }
        alpha = max(alpha, score);
        if (alpha >= beta) break;
    }

    TTEntry store;
    store.depth = depth;
    store.score = to_tt_score(bestScore, ply);
    store.best = bestMove;
    if (bestScore <= alphaOrig) store.flag = 2; // upper
    else if (bestScore >= beta) store.flag = 1; // lower
    else store.flag = 0; // exact
    tt[pos.hash] = store;

    return bestScore;
}

string move_to_uci(const Move &m){
    string s = square_to_coord(m.from) + square_to_coord(m.to);
    if (m.promo) s += (char)tolower(m.promo);
    return s;
}

int main(int argc, char **argv){
    init_zobrist();
    string fen = "3B4/8/2pk2b1/n1Nn1p2/1P3P2/2NR4/2P5/1K3B2 w - - 0 1";
    int mateIn = 5;
    if (const char* envFen = getenv("FEN")) fen = envFen;
    if (const char* envMate = getenv("MATE_IN")) mateIn = max(1, atoi(envMate));
    if (argc > 1) fen = argv[1];
    if (argc > 2) mateIn = max(1, atoi(argv[2]));
    Position pos = parse_fen(fen);
    int depth = mateIn * 2; // mate in N for white = 2N ply
    int score = 0;
    for (int d = 1; d <= depth; d++) {
        score = negamax(pos, d, 0, -MATE_SCORE, MATE_SCORE);
        if (score >= MATE_SCORE - d) break; // found mate within d ply
    }

    if (score >= MATE_SCORE - depth) {
        cout << "Mate in " << mateIn << " found. Line (UCI):\n";
        Position cur = pos;
        for (int ply = 0; ply < depth; ply++) {
            auto it = tt.find(cur.hash);
            if (it == tt.end() || it->second.best.from == -1) break;
            Move m = it->second.best;
            // verify legal
            auto legal = generate_legal_moves(cur);
            bool ok = false;
            for (auto &lm : legal) {
                if (lm.from == m.from && lm.to == m.to && lm.promo == m.promo) { ok = true; break; }
            }
            if (!ok) break;
            cout << move_to_uci(m);
            if (ply % 2 == 0) cout << "  ";
            else cout << "\n";
            cur = make_move(cur, m);
        }
        if (depth % 2 == 1) cout << "\n";
    } else {
        cout << "No forced mate in " << mateIn << " found (within depth " << depth << ").\n";
    }
    return 0;
}
