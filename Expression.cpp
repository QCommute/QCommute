#include "Expression.h"
#include <iostream>
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <utility>
#include "SerializationHelpers.h"

Expression::Expression(const std::string& s)
{
    im = false;
    dim = 0;
    numSigmaX = 0;
    numSigmaY = 0;
    std::vector<Sigma1d> lst1;
    std::vector<Sigma2d> lst2;
    std::vector<Sigma3d> lst3;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == 'i') {
            im = true;
            i++;
        } else if (s[i] == '[') {
            size_t end = i + 1;
            while (end < s.size() && s[end] != ']')
                end++;
            assert(end < s.size());
            poly = Poly(s.substr(i, end - i + 1));
            i = end + 1;
        } else if (s[i] == 'S') {
            size_t tmp;
            size_t j = 1;
            while (s[i + j] != ')') {
                j++;
            }
            if (j == 4) {
                lst1.emplace_back(s, i, tmp);
                dim = 1;
            } else if (j == 6) {
                lst2.emplace_back(s, i, tmp);
                dim = 2;
            } else if (j == 8) {
                lst3.emplace_back(s, i, tmp);
                dim = 3;
            } else {
                assert(0);
            }
            i = tmp;
        } else {
            assert(0);
        }
    }

    if (!lst1.empty()) {
        assert(lst2.empty());
        assert(lst3.empty());
        setSigmas1D(lst1.data(), lst1.size());
    } else if (!lst2.empty()) {
        assert(lst1.empty());
        assert(lst3.empty());
        setSigmas2D(lst2.data(), lst2.size());
    } else if (!lst3.empty()) {
        assert(lst1.empty());
        assert(lst2.empty());
        setSigmas3D(lst3.data(), lst3.size());
    }
}

Expression::Expression(const std::vector<uint8_t>& data, size_t& ptr) {
    numSigmaX = deserializeUInt32(data, ptr);
    numSigmaY = deserializeUInt32(data, ptr);
    uint32_t numSigmaZ = deserializeUInt32(data, ptr);
    im = deserializeUInt8(data, ptr) == 1;
    dim = deserializeUInt8(data, ptr);
    size_t numCoords = static_cast<size_t>(numSigmaX + numSigmaY + numSigmaZ) * static_cast<size_t>(dim);
    sigmaCoords.reserve(numCoords);
    for (size_t i = 0; i < numCoords; i++)
        sigmaCoords.push_back(deserializeInt32(data, ptr));
    poly = Poly(data, ptr);
}

Expression::Expression(const Sigma<1>* v, size_t vSize, const Poly& r, bool imm) {
    im = imm;
    dim = 1;
    setSigmas1D(v, vSize);
    poly = r;
}

Expression::Expression(const Sigma<2>* v, size_t vSize, const Poly& r, bool imm) {
    im = imm;
    dim = 2;
    setSigmas2D(v, vSize);
    poly = r;
}

Expression::Expression(const Sigma<3>* v, size_t vSize, const Poly& r, bool imm) {
    im = imm;
    dim = 3;
    setSigmas3D(v, vSize);
    poly = r;
}

void Expression::setSigmas1D(const Sigma<1>* sigmas, size_t sigmasSize) {
    numSigmaX = 0;
    numSigmaY = 0;
    sigmaCoords.clear();

    std::vector<Sigma1d> tmp(sigmas, sigmas + sigmasSize);
    std::sort(tmp.begin(), tmp.end(), [&](const Sigma1d& ptr1, const Sigma1d& ptr2) {
        if (ptr1.getC() != ptr2.getC())
            return ptr1.getC() < ptr2.getC();
        return ptr1.getPoint() < ptr2.getPoint();
    });
    for (size_t i = 0; i < tmp.size(); i++) {
        sigmaCoords.push_back(tmp[i].getPoint().p[0]);
        if (tmp[i].getC() == 1)
            numSigmaX++;
        else if (tmp[i].getC() == 2)
            numSigmaY++;
    }
}

void Expression::setSigmas2D(const Sigma<2>* sigmas, size_t sigmasSize) {
    numSigmaX = 0;
    numSigmaY = 0;
    sigmaCoords.clear();

    std::vector<Sigma2d> tmp(sigmas, sigmas + sigmasSize);
    std::sort(tmp.begin(), tmp.end(), [&](const Sigma2d& ptr1, const Sigma2d& ptr2) {
        if (ptr1.getC() != ptr2.getC())
            return ptr1.getC() < ptr2.getC();
        return ptr1.getPoint() < ptr2.getPoint();
    });
    for (size_t i = 0; i < tmp.size(); i++) {
        sigmaCoords.push_back(tmp[i].getPoint().p[0]);
        sigmaCoords.push_back(tmp[i].getPoint().p[1]);
        if (tmp[i].getC() == 1)
            numSigmaX++;
        else if (tmp[i].getC() == 2)
            numSigmaY++;
    }
}

void Expression::setSigmas3D(const Sigma<3>* sigmas, size_t sigmasSize) {
    numSigmaX = 0;
    numSigmaY = 0;
    sigmaCoords.clear();

    std::vector<Sigma3d> tmp(sigmas, sigmas + sigmasSize);
    std::sort(tmp.begin(), tmp.end(), [&](const Sigma3d& ptr1, const Sigma3d& ptr2) {
        if (ptr1.getC() != ptr2.getC())
            return ptr1.getC() < ptr2.getC();
        return ptr1.getPoint() < ptr2.getPoint();
    });
    for (size_t i = 0; i < tmp.size(); i++) {
        sigmaCoords.push_back(tmp[i].getPoint().p[0]);
        sigmaCoords.push_back(tmp[i].getPoint().p[1]);
        sigmaCoords.push_back(tmp[i].getPoint().p[2]);
        if (tmp[i].getC() == 1)
            numSigmaX++;
        else if (tmp[i].getC() == 2)
            numSigmaY++;
    }
}

template<size_t D>
void Expression::setSigmasFromPointSorted(const Sigma<D>* sigmas, size_t sigmasSize) {
    numSigmaX = 0;
    numSigmaY = 0;
    for (size_t i = 0; i < sigmasSize; i++) {
        int c = sigmas[i].getC();
        if (c == 1)
            numSigmaX++;
        else if (c == 2)
            numSigmaY++;
    }

    sigmaCoords.resize(sigmasSize * D);
    size_t idxX = 0;
    size_t idxY = static_cast<size_t>(numSigmaX) * D;
    size_t idxZ = static_cast<size_t>(numSigmaX + numSigmaY) * D;

    for (size_t i = 0; i < sigmasSize; i++) {
        int c = sigmas[i].getC();
        const Point<D>& pt = sigmas[i].getPoint();
        size_t& dst = (c == 1) ? idxX : ((c == 2) ? idxY : idxZ);
        for (size_t d = 0; d < D; d++) {
            sigmaCoords[dst++] = pt.p[d];
        }
    }
}

template<>
std::vector<Sigma<1>> Expression::getList<1>() const {
    if (dim == 0)
        return {};
    assert(dim == 1);

    std::vector<Sigma<1>> res;
    res.reserve(sigmaCoords.size());
    for (size_t i = 0; i < sigmaCoords.size(); i++)
        res.push_back(Sigma<1>({sigmaCoords[i]}, (i < numSigmaX) ? 1 : ((i < numSigmaX + numSigmaY) ? 2 : 3)));
    return res;
}

template<>
std::vector<Sigma<2>> Expression::getList<2>() const {
    if (dim == 0)
        return {};
    assert(dim == 2);

    std::vector<Sigma<2>> res;
    res.reserve(sigmaCoords.size() / 2);
    for (size_t i = 0; i < sigmaCoords.size(); i += 2)
        res.push_back(Sigma<2>({sigmaCoords[i], sigmaCoords[i + 1]}, (i / 2 < numSigmaX) ? 1 : ((i / 2 < numSigmaX + numSigmaY) ? 2 : 3)));
    return res;
}

template<>
std::vector<Sigma<3>> Expression::getList<3>() const {
    if (dim == 0)
        return {};
    assert(dim == 3);

    std::vector<Sigma<3>> res;
    res.reserve(sigmaCoords.size() / 3);
    for (size_t i = 0; i < sigmaCoords.size(); i += 3)
        res.push_back(Sigma<3>({sigmaCoords[i], sigmaCoords[i + 1], sigmaCoords[i + 2]}, (i / 3 < numSigmaX) ? 1 : ((i / 3 < numSigmaX + numSigmaY) ? 2 : 3)));
    return res;
}

Poly& Expression::getPoly() {
    return poly;
}

const Poly& Expression::getPoly() const {
    return poly;
}

std::tuple<size_t, size_t, size_t> Expression::getNumSigmas() const {
    if (dim == 0) {
        assert(sigmaCoords.empty());
        return {0, 0, 0};
    }
    return {numSigmaX, numSigmaY, sigmaCoords.size() / static_cast<size_t>(dim) - numSigmaX - numSigmaY};
}

template<size_t D>
void commuteImpl(const Expression& O1, const Expression& O2,
                 const LazyTermCallback& callback) {
    // Prepare lazy polynomial product (no GMP operations are executed unless requested)
    LazyCommutatorPoly lazyPoly(O1.poly, O2.poly);

    std::vector<Sigma<D>> lst = O1.getList<D>();
    std::sort(lst.begin(), lst.end(), [&](const Sigma<D>& s1, const Sigma<D>& s2) {
        return s1.getPoint() < s2.getPoint();
    });
    std::vector<Sigma<D>> lst1 = O2.getList<D>();
    std::sort(lst1.begin(), lst1.end(), [&](const Sigma<D>& s1, const Sigma<D>& s2) {
        return s1.getPoint() < s2.getPoint();
    });

    std::vector<Sigma<D>> lst3(lst.size() + lst1.size());
    for (size_t i = 0; i < lst.size(); i++) {
        for (size_t j = 0; j < lst1.size(); j++) {
            auto s1 = lst[i];
            auto s11 = lst1[j];

            if (s1.getC() == s11.getC()) {
                continue;
            }
            int imm = 0;
            int nc = LeviChivita(s1.getC(), s11.getC());
            imm++;
            if (O2.im == true) {
                imm++;
            }
            if (O1.im == true) {
                imm++;
            }
            if (nc < 0) {
                imm += 2;
                nc = nc * (-1);
            }

            // Build the list of sigmas sorted by lattice point;
            // sigmas landing on the same point collapse
            Point<D> pd = s11.getPoint() - s1.getPoint();
            Point<D> deltaLst1 = -Point<D>::elementwiseMin(pd, Point<D>());
            Point<D> deltaLst = Point<D>::elementwiseMax(Point<D>(), pd);
            size_t lst3Size = 0;
            size_t ptr = 0, ptr1 = 0;
            int nn = 0;
            while (ptr < lst.size() || ptr1 < lst1.size()) {
                if (ptr1 == j)
                    ptr1++;
                else {
                    Sigma<D> t;
                    if (ptr1 < lst1.size() && (ptr == lst.size() || (lst1[ptr1].getPoint() + deltaLst1 < lst[ptr].getPoint() + deltaLst))) {
                        t = lst1[ptr1];
                        t.setPoint(t.getPoint() + deltaLst1);
                        ptr1++;
                    } else {
                        t = lst[ptr];
                        if (ptr == i)
                            t.setC(nc);
                        t.setPoint(t.getPoint() + deltaLst);
                        ptr++;
                    }

                    if (lst3Size > 0 && lst3[lst3Size - 1].getPoint() == t.getPoint()) {
                        if (lst3[lst3Size - 1].getC() == t.getC())
                            lst3Size--;
                        else {
                            nn++;
                            int nc2 = LeviChivita(lst3[lst3Size - 1].getC(), t.getC());
                            imm++;
                            if (nc2 < 0) {
                                nc2 = -nc2;
                                imm += 2;
                            }
                            lst3[lst3Size - 1].setC(nc2);
                        }
                    } else {
                        lst3[lst3Size++] = t;
                    }
                }
            }

            if ((nn % 2) != 0) {
                continue;
            }

            // Shift minimum coordinate > 1 down to point 1
            if (lst3Size > 0) {
                Point<D> mp = lst3[0].getPoint();
                for (size_t k = 1; k < lst3Size; k++)
                    mp = Point<D>::elementwiseMin(mp, lst3[k].getPoint());

                Point<D> delta;
                for (size_t k = 0; k < D; k++)
                    delta.p[k] = (mp.p[k] > 1) ? (-mp.p[k] + 1) : 0;
                for (size_t k = 0; k < lst3Size; k++)
                    lst3[k].setPoint(lst3[k].getPoint() + delta);
            }

            // Construct structural Expression without copying GMP polynomials yet
            imm = imm % 4;
            Expression newExpr;
            newExpr.im = ((imm % 2) == 1);
            newExpr.dim = static_cast<int32_t>(D);
            newExpr.setSigmasFromPointSorted<D>(lst3.data(), lst3Size);

            bool isNegative = (imm == 2 || imm == 3);
            callback(std::move(newExpr), lazyPoly, isNegative);
        }
    }
}

void Expression::Commute(const Expression& O, const LazyTermCallback& callback) const {
    if (sigmaCoords.empty() || O.sigmaCoords.empty())
        return;
    assert(dim == O.dim);
    assert(dim <= 3);

    if (dim == 1)
        commuteImpl<1>(*this, O, callback);
    else if (dim == 2)
        commuteImpl<2>(*this, O, callback);
    else
        commuteImpl<3>(*this, O, callback);
}

void Expression::Commute(const Expression& O,
                         std::function<void(Expression&& newExpression)> callback) const {
    LazyTermCallback wrapper = [&](Expression&& newExpr,
                                   const LazyCommutatorPoly& lazyPoly,
                                   bool isNegative) {
        newExpr.poly = lazyPoly.get(isNegative);
        callback(std::move(newExpr));
    };
    Commute(O, wrapper);
}

SingleSiteDissipator::SingleSiteDissipator(const std::vector<Expression>& terms) {
    Poly c[3]; // c[0] = c_x, c[1] = c_y, c[2] = c_z
    for (const auto& t : terms) {
        if (t.isImaginary()) {
            std::cerr << "CRITICAL ERROR: Jump operators in C: must be Hermitian (no 'i' prefactor)." << std::endl;
            std::abort();
        }
        auto [nx, ny, nz] = t.getNumSigmas();
        if (nx + ny + nz != 1) {
            std::cerr << "CRITICAL ERROR: Each line in C: must be a single-site Pauli operator." << std::endl;
            std::abort();
        }
        if (nx == 1)
            c[0] += t.getPoly();
        else if (ny == 1)
            c[1] += t.getPoly();
        else
            c[2] += t.getPoly();
    }

    Poly c2[3] = {c[0] * c[0], c[1] * c[1], c[2] * c[2]};
    halfDiagPoly[0] = c2[1];
    halfDiagPoly[0] += c2[2];
    halfDiagPoly[1] = c2[0];
    halfDiagPoly[1] += c2[2];
    halfDiagPoly[2] = c2[0];
    halfDiagPoly[2] += c2[1];

    for (int mu = 0; mu < 3; mu++) {
        for (int nu = 0; nu < 3; nu++) {
            if (mu != nu)
                halfOffPoly[mu][nu] = c[mu] * c[nu];
        }
    }
}

template<size_t D>
void dissipateImpl(const Expression& O, const SingleSiteDissipator& diss,
                   const LazyTermCallback& callback) {
    if (O.sigmaCoords.empty())
        return;

    // 1. Combined diagonal contribution across all occupied sites of O
    auto [nx, ny, nz] = O.getNumSigmas();
    Poly halfDiagWeight;
    if (nx > 0 && !diss.halfDiagPoly[0].isZero())
        halfDiagWeight += diss.halfDiagPoly[0] * static_cast<int>(nx);
    if (ny > 0 && !diss.halfDiagPoly[1].isZero())
        halfDiagWeight += diss.halfDiagPoly[1] * static_cast<int>(ny);
    if (nz > 0 && !diss.halfDiagPoly[2].isZero())
        halfDiagWeight += diss.halfDiagPoly[2] * static_cast<int>(nz);

    if (!halfDiagWeight.isZero()) {
        Expression diagExpr;
        diagExpr.im = !O.im;
        diagExpr.dim = O.dim;
        diagExpr.numSigmaX = O.numSigmaX;
        diagExpr.numSigmaY = O.numSigmaY;
        diagExpr.sigmaCoords = O.sigmaCoords;

        LazyCommutatorPoly lazyDiag(O.poly, halfDiagWeight);
        // O.im == false -> +2 * i; O.im == true -> i * i = -1 -> -2
        callback(std::move(diagExpr), lazyDiag, O.im);
    }

    // 2. Off-diagonal single-site Pauli flips (shared lazy polynomial products)
    LazyCommutatorPoly lazyOff01(O.poly, diss.halfOffPoly[0][1]);
    LazyCommutatorPoly lazyOff02(O.poly, diss.halfOffPoly[0][2]);
    LazyCommutatorPoly lazyOff12(O.poly, diss.halfOffPoly[1][2]);
    const LazyCommutatorPoly* lazyOff[3][3] = {
        {nullptr, &lazyOff01, &lazyOff02},
        {&lazyOff01, nullptr, &lazyOff12},
        {&lazyOff02, &lazyOff12, nullptr}
    };

    std::vector<Sigma<D>> lst = O.getList<D>();
    std::sort(lst.begin(), lst.end(), [](const Sigma<D>& s1, const Sigma<D>& s2) {
        return s1.getPoint() < s2.getPoint();
    });

    for (size_t m = 0; m < lst.size(); m++) {
        int mu = lst[m].getC();
        for (int nu = 1; nu <= 3; nu++) {
            if (nu == mu || diss.halfOffPoly[mu - 1][nu - 1].isZero())
                continue;

            lst[m].setC(nu);
            Expression newExpr;
            newExpr.im = !O.im;
            newExpr.dim = static_cast<int32_t>(D);
            newExpr.setSigmasFromPointSorted<D>(lst.data(), lst.size());
            lst[m].setC(mu);

            // Off-diagonal carries an extra minus sign relative to diagonal -> !O.im
            callback(std::move(newExpr), *lazyOff[mu - 1][nu - 1], !O.im);
        }
    }
}

void Expression::Dissipate(const SingleSiteDissipator& diss,
                           const LazyTermCallback& callback) const {
    if (sigmaCoords.empty())
        return;
    assert(dim >= 1 && dim <= 3);
    if (dim == 1)
        dissipateImpl<1>(*this, diss, callback);
    else if (dim == 2)
        dissipateImpl<2>(*this, diss, callback);
    else
        dissipateImpl<3>(*this, diss, callback);
}

void Expression::canonicalize() {
    if (sigmaCoords.empty() || dim <= 0)
        return;

    int minCoord[3] = {
        sigmaCoords[0],
        (dim >= 2) ? sigmaCoords[1] : 0,
        (dim >= 3) ? sigmaCoords[2] : 0
    };

    const size_t step = static_cast<size_t>(dim);
    for (size_t i = 0; i < sigmaCoords.size(); i += step) {
        for (int32_t d = 0; d < dim; d++) {
            int val = sigmaCoords[i + static_cast<size_t>(d)];
            if (val < minCoord[d])
                minCoord[d] = val;
        }
    }

    for (size_t i = 0; i < sigmaCoords.size(); i += step) {
        for (int32_t d = 0; d < dim; d++) {
            int delta = (minCoord[d] > 1) ? (1 - minCoord[d]) : 0;
            sigmaCoords[i + static_cast<size_t>(d)] += delta;
        }
    }
}

size_t Expression::structuralHash() const {
    if (sigmaCoords.empty())
        return 0;
    size_t res = static_cast<size_t>(dim) * 0x9e3779b97f4a7c15ULL
               ^ (static_cast<size_t>(numSigmaX) << 16)
               ^ static_cast<size_t>(numSigmaY);
    for (size_t i = 0; i < sigmaCoords.size(); i++)
        res = res * 0x159fa76bcULL + static_cast<size_t>(sigmaCoords[i] + 1);
    return res;
}

bool Expression::samePauliString(const Expression& other) const {
    if (numSigmaX != other.numSigmaX || numSigmaY != other.numSigmaY)
        return false;
    if (sigmaCoords.empty() || other.sigmaCoords.empty())
        return sigmaCoords.empty() && other.sigmaCoords.empty();
    return (dim == other.dim) && (sigmaCoords == other.sigmaCoords);
}

bool Expression::operator==(const Expression& ex1) const {
    if (im != ex1.im || numSigmaX != ex1.numSigmaX || numSigmaY != ex1.numSigmaY)
        return false;

    if (sigmaCoords.empty())
        return ex1.sigmaCoords.empty();
    if (ex1.sigmaCoords.empty())
        return sigmaCoords.empty();

    if (dim != ex1.dim)
        return false;
    return sigmaCoords == ex1.sigmaCoords;
}

bool Expression::operator<(const Expression& ex1) const {
    if (im != ex1.im)
        return im;
    if (numSigmaX != ex1.numSigmaX)
        return numSigmaX < ex1.numSigmaX;
    if (numSigmaY != ex1.numSigmaY)
        return numSigmaY < ex1.numSigmaY;

    if (sigmaCoords.empty() != ex1.sigmaCoords.empty())
        return sigmaCoords.empty();

    if (dim != ex1.dim)
        return dim < ex1.dim;
    return sigmaCoords < ex1.sigmaCoords;
}

int LeviChivita(int i, int j) {
    if (i == 1) {
        if (j == 2) return 3;
        if (j == 3) return -2;
    }
    if (i == 2) {
        if (j == 3) return 1;
        if (j == 1) return -3;
    }
    if (i == 3) {
        if (j == 2) return -1;
        if (j == 1) return 2;
    }
    return 0;
}

void Expression::print() const {
    if (im == true) {
        std::cout << "i*";
    }
    poly.print();

    if (dim == 1) {
        auto lst1 = getList<1>();
        for (size_t i = 0; i < lst1.size(); i++) {
            std::cout << '*';
            lst1[i].print();
        }
    } else if (dim == 2) {
        auto lst2 = getList<2>();
        for (size_t i = 0; i < lst2.size(); i++) {
            std::cout << '*';
            lst2[i].print();
        }
    } else if (dim == 3) {
        auto lst3 = getList<3>();
        for (size_t i = 0; i < lst3.size(); i++) {
            std::cout << '*';
            lst3[i].print();
        }
    }
    std::cout << std::endl;
}

void Expression::serialize(std::vector<uint8_t>& res) const {
    serializeUInt32(res, numSigmaX);
    serializeUInt32(res, numSigmaY);
    serializeUInt32(res, static_cast<uint32_t>(sigmaCoords.size() / static_cast<size_t>(dim) - numSigmaX - numSigmaY));
    serializeUInt8(res, im ? 1 : 0);
    serializeUInt8(res, static_cast<uint8_t>(dim));
    for (size_t i = 0; i < sigmaCoords.size(); i++)
        serializeInt32(res, sigmaCoords[i]);
    poly.serialize(res);
}

size_t ExpressionHasher::operator()(const Expression& expr) const {
    if (expr.sigmaCoords.empty())
        return expr.im ? 1 : 0;
    size_t res = expr.dim * 2 + (expr.im ? 1 : 0);
    for (size_t i = 0; i < expr.sigmaCoords.size(); i++)
        res = res * 0x159fa76bc + expr.sigmaCoords[i] + 1;
    return res;
}
