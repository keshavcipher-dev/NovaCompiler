# Complex Programs in Nova

This file contains 5 complex algorithms written in Nova. You can copy and paste any of these programs into a `.nova` file (e.g. `test.nova`) and run them natively using the compiler driver:
```powershell
C:\Users\prash\OneDrive\Desktop\Pro\NovaCompiler\build\src\novac.exe test.nova
```

---

## 1. Sieve of Eratosthenes (Prime Number Finder)

This program finds all prime numbers up to 30 using a boolean flags array. It loops through, marks multiples of primes as non-prime, and prints the remaining primes.

```javascript
print("--- Sieve of Eratosthenes ---");
print("Primes up to 30:");

// 0 represents prime, 1 represents composite (not prime)
// Initialize array of size 31 with 0s
let isComposite = [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0];

// 0 and 1 are not primes
isComposite[0] = 1;
isComposite[1] = 1;

for (let i = 2; i * i <= 30; i = i + 1) {
    if (isComposite[i] == 0) {
        // Mark all multiples of i starting from i * i as composite
        for (let j = i * i; j <= 30; j = j + i) {
            isComposite[j] = 1;
        }
    }
}

// Print all prime numbers
for (let p = 2; p <= 30; p = p + 1) {
    if (isComposite[p] == 0) {
        print(p);
    }
}
```

---

## 2. Matrix Multiplication (2D Array Operations)

This program performs matrix multiplication on two $2 \times 2$ matrices using a triple-nested loop and prints the resulting product matrix.

```javascript
print("--- Matrix Multiplication ---");

// Define 2x2 Matrix A
let A = [
    [1, 2],
    [3, 4]
];

// Define 2x2 Matrix B
let B = [
    [5, 6],
    [7, 8]
];

// Result Matrix C initialized to 0
let C = [
    [0, 0],
    [0, 0]
];

// Perform Multiplication: C[i][j] = sum(A[i][k] * B[k][j])
for (let i = 0; i < 2; i = i + 1) {
    for (let j = 0; j < 2; j = j + 1) {
        let sum = 0;
        for (let k = 0; k < 2; k = k + 1) {
            sum = sum + A[i][k] * B[k][j];
        }
        C[i][j] = sum;
    }
}

// Print Result Matrix C
print("Result Matrix row 0:");
print(C[0][0]);
print(C[0][1]);

print("Result Matrix row 1:");
print(C[1][0]);
print(C[1][1]);
```

---

## 3. Bubble Sort Algorithm

This program sorts an unsorted array of 6 integers in ascending order using the Bubble Sort algorithm and prints the sorted array.

```javascript
print("--- Bubble Sort ---");

let arr = [64, 34, 25, 12, 22, 11];
let n = 6;

print("Original array:");
for (let i = 0; i < n; i = i + 1) {
    print(arr[i]);
}

// Perform Bubble Sort
for (let i = 0; i < n - 1; i = i + 1) {
    for (let j = 0; j < n - i - 1; j = j + 1) {
        if (arr[j] > arr[j + 1]) {
            // Swap elements
            let temp = arr[j];
            arr[j] = arr[j + 1];
            arr[j + 1] = temp;
        }
    }
}

print("Sorted array in ascending order:");
for (let i = 0; i < n; i = i + 1) {
    print(arr[i]);
}
```

---

## 4. Recursive Binary Search

This program implements a recursive Binary Search on a sorted array of integers to find a target value. It prints the index of the target if found, or `-1` if it is not present.

```javascript
print("--- Binary Search ---");

// Helper function to search array bounds
func binarySearch(arr, low, high, target) {
    if (high >= low) {
        // Integer division approximation
        let mid = low + (high - low) / 2;

        // If element is present at the middle
        if (arr[mid] == target) {
            return mid;
        }

        // If element is smaller than mid, it is in left subarray
        if (arr[mid] > target) {
            return binarySearch(arr, low, mid - 1, target);
        }

        // Else the element is in right subarray
        return binarySearch(arr, mid + 1, high, target);
    }

    // Element is not present in array
    return -1;
}

let sortedArr = [2, 3, 4, 10, 40];
let size = 5;
let targetValue = 10;

let resultIndex = binarySearch(sortedArr, 0, size - 1, targetValue);
print("Searching for target:");
print(targetValue);
print("Found at index:");
print(resultIndex); // Should print index 3
```

---

## 5. Greatest Common Divisor (GCD) & Least Common Multiple (LCM)

This program calculates the Greatest Common Divisor (using the Euclidean algorithm) and Least Common Multiple of two numbers and prints them out.

```javascript
print("--- GCD and LCM ---");

// Recursive function to calculate GCD using Euclidean algorithm
func getGCD(a, b) {
    if (b == 0) {
        return a;
    }
    return getGCD(b, a % b);
}

// Function to calculate LCM
func getLCM(a, b, gcd) {
    return (a * b) / gcd;
}

let num1 = 36;
let num2 = 60;

let gcdVal = getGCD(num1, num2);
let lcmVal = getLCM(num1, num2, gcdVal);

print("Number 1:");
print(num1);
print("Number 2:");
print(num2);

print("Greatest Common Divisor (GCD):");
print(gcdVal); // Should print 12

print("Least Common Multiple (LCM):");
print(lcmVal); // Should print 180
```
