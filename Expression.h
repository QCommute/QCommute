#pragma once

#include <vector>
#include <string>
#include <cstdio>
#include <cstdint>
#include <tuple>
#include <functional>
#include "Sigma.h"
#include "Poly.h"

/**
 * @brief Return the Levi-Civita symbol ε_{ijk} for Pauli-algebra commutation.
 *
 * Given two Pauli-type indices i, j ∈ {1, 2, 3} (standing for x, y, z),
 * returns the signed index k such that [σᵢ, σⱼ] = 2i ε_{ijk} σₖ, or 0 if
 * i == j. The magnitude of the return value is always k (the third index),
 * and its sign encodes whether the Levi-Civita symbol is +1 or -1.
 */
int LeviChivita(int i, int j);

/**
 * @brief Lazy evaluator for the commutator/dissipator polynomial (+/- 2 * p1 * p2).
 *
 * Defers expensive GMP polynomial multiplications until at least one generated
 * Pauli string passes the hash-window or polarization filter.
 */
class LazyCommutatorPoly {
private:
    const Poly* p1_;
    const Poly* p2_;
    mutable Poly posPoly_;
    mutable Poly negPoly_;
    mutable bool posComputed_ = false;
    mutable bool negComputed_ = false;

public:
    LazyCommutatorPoly(const Poly& p1, const Poly& p2) : p1_(&p1), p2_(&p2) {}

    /** @brief Return +2 * (*p1_) * (*p2_) if !negative, or -2 * (*p1_) * (*p2_) if negative. */
    const Poly& get(bool negative) const {
        if (!posComputed_) {
            posPoly_ = (*p1_) * (*p2_);
            posPoly_ *= 2;
            posComputed_ = true;
        }
        if (!negative)
            return posPoly_;
        if (!negComputed_) {
            negPoly_ = posPoly_ * (-1);
            negComputed_ = true;
        }
        return negPoly_;
    }
};

class Expression;
struct SingleSiteDissipator;

/** @brief Callback signature for lazy polynomial accumulation in hash windows. */
using LazyTermCallback = std::function<void(Expression&& newExpression,
                                            const LazyCommutatorPoly& lazyPoly,
                                            bool isNegative)>;

/**
 * @brief A single term in a sum-of-Pauli-strings operator.
 *
 * An Expression represents one summand of the form
 *
 *     (polynomial coefficient) × i^(0 or 1) × σ_{a₁}(r₁) σ_{a₂}(r₂) … σ_{aₙ}(rₙ)
 *
 * where each σ_{aₖ}(rₖ) is a Pauli operator (x, y, or z) at lattice site rₖ,
 * and the coefficient is an element of ℤ[h₀, h₁, …] (a polynomial in the
 * coupling constants).
 *
 * **Canonical form**: Pauli operators are always stored sorted first by type
 * (x < y < z) and then by site coordinate. This makes equality testing O(n)
 * and hashing straightforward.
 *
 * **Supported lattice dimensions**: 1-D, 2-D, and 3-D (selected automatically
 * when parsing the input string).
 */
class Expression {
    friend struct ExpressionHasher;

    template<size_t D>
    friend void commuteImpl(const Expression& O1, const Expression& O2,
                            const LazyTermCallback& callback);

    template<size_t D>
    friend void dissipateImpl(const Expression& O, const SingleSiteDissipator& diss,
                              const LazyTermCallback& callback);

private:
    Poly poly;                    ///< Polynomial coefficient (exact, arbitrary precision).
    std::vector<int> sigmaCoords; ///< Packed site coordinates in canonical order.
    uint32_t numSigmaX = 0;       ///< Number of σˣ operators.
    uint32_t numSigmaY = 0;       ///< Number of σʸ operators.
    int32_t  dim = 0;             ///< Lattice dimension (0 = undefined / empty).
    bool im = false;              ///< True if the overall prefactor includes a factor of i.

    void setSigmas1D(const Sigma<1>* sigmas, size_t sigmasSize);
    void setSigmas2D(const Sigma<2>* sigmas, size_t sigmasSize);
    void setSigmas3D(const Sigma<3>* sigmas, size_t sigmasSize);

    /**
     * @brief Populate sigmaCoords and sigma counts in O(N) from a point-sorted array.
     *
     * Partitions sigmas by Pauli type (x=1, y=2, z=3) in a single linear pass
     * while preserving point order within each type, avoiding std::sort.
     */
    template<size_t D>
    void setSigmasFromPointSorted(const Sigma<D>* sigmas, size_t sigmasSize);

    template<size_t D>
    std::vector<Sigma<D>> getList() const;

public:
    /** @brief Default-construct an empty (zero) expression. */
    Expression() = default;

    /**
     * @brief Parse an expression from a human-readable string.
     *
     * The expected format is the same as produced by `print()`.
     * Example: `"[1,1]*Sx(1)*Sy(2)"` represents i⁰ × h₀ × σˣ(1) σʸ(2).
     */
    Expression(const std::string& s);

    /**
     * @brief Construct from a Pauli-operator list and a polynomial coefficient.
     */
    Expression(const Sigma<1>* v, size_t vSize, const Poly& r, bool imm);
    Expression(const Sigma<2>* v, size_t vSize, const Poly& r, bool imm);
    Expression(const Sigma<3>* v, size_t vSize, const Poly& r, bool imm);

    /**
     * @brief Deserialise from a byte buffer.
     * @param data  Buffer produced by a previous serialize() call.
     * @param ptr   Read cursor; advanced past the consumed bytes on return.
     */
    Expression(const std::vector<uint8_t>& data, size_t& ptr);

    /**
     * @brief Compute the commutator [*this, O] with lazy polynomial evaluation.
     *
     * The callback receives the structural Expression (with an empty Poly),
     * a LazyCommutatorPoly reference, and the sign flag `isNegative`.
     */
    void Commute(const Expression& O, const LazyTermCallback& callback) const;

    /**
     * @brief Compute the commutator [*this, O] and deliver each complete term
     *        to @p callback (eager polynomial evaluation overload).
     */
    void Commute(const Expression& O,
                 std::function<void(Expression&& newExpression)> callback) const;

    /**
     * @brief Evaluate the single-site dissipative superoperator +(i/2) sum_j [C_j, [C_j, *this]].
     */
    void Dissipate(const SingleSiteDissipator& diss,
                   const LazyTermCallback& callback) const;

    /**
     * @brief Test structural equality (same `im` flag and same Pauli string, ignoring coefficient).
     */
    bool operator==(const Expression& ex1) const;

    /**
     * @brief Strict weak ordering compatible with operator==.
     */
    bool operator<(const Expression& ex1) const;

    /** @brief Return a mutable reference to the polynomial coefficient. */
    Poly& getPoly();

    /** @brief Return a const reference to the polynomial coefficient. */
    const Poly& getPoly() const;

    /** @brief Return true if the overall prefactor contains a factor of i. */
    bool isImaginary() const { return im; }

    /** @brief Set the imaginary prefactor flag. */
    void setImaginary(bool newIm) { im = newIm; }

    /** @brief Reset the polynomial coefficient to zero. */
    void clearPoly() { poly = Poly(); }

    /**
     * @brief Shift minimum coordinate > 1 down to 1 along each active dimension,
     *        matching the translational representative produced by commuteImpl.
     */
    void canonicalize();

    /** @brief Hash only the Pauli-string structure (dim, counts, coordinates), ignoring `im` and `poly`. */
    size_t structuralHash() const;

    /** @brief Compare only the Pauli-string structure, ignoring `im` and `poly`. */
    bool samePauliString(const Expression& other) const;

    /**
     * @brief Return the counts of σˣ, σʸ, and σᶻ operators.
     * @return Tuple (numX, numY, numZ).
     */
    std::tuple<size_t, size_t, size_t> getNumSigmas() const;

    /** @brief Print the expression in human-readable form to stdout. */
    void print() const;

    /**
     * @brief Append the serialised representation to @p res.
     */
    void serialize(std::vector<uint8_t>& res) const;
};

/**
 * @brief Precomputed quadratic polynomials for a Hermitian single-site Lindblad
 *        jump operator C_j = c_x * σ_j^x + c_y * σ_j^y + c_z * σ_j^z.
 *
 * Evaluates +(i/2) * sum_j [C_j, [C_j, O]] analytically in exact integer arithmetic.
 * The factor of 2 is applied lazily by LazyCommutatorPoly::get().
 */
struct SingleSiteDissipator {
    Poly halfDiagPoly[3];   ///< [0]: c_y^2 + c_z^2, [1]: c_x^2 + c_z^2, [2]: c_x^2 + c_y^2
    Poly halfOffPoly[3][3]; ///< [mu][nu]: c_mu * c_nu for mu != nu

    explicit SingleSiteDissipator(const std::vector<Expression>& terms);
};

/**
 * @brief Hash functor for Expression, suitable for use with std::unordered_*.
 */
struct ExpressionHasher {
    size_t operator()(const Expression& expr) const;
};
