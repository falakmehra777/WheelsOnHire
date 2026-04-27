# WheelsOnHire - Vehicle Rental Management System

A full-stack car rental platform for Dehradun, Uttarakhand.
Built with HTML/CSS/JavaScript (frontend) and C++ (backend).
Uses file-based storage with pipe-delimited (.dat) files.

---

## Project Structure

```
WheelsOnHire/
├── frontend/                  HTML pages and assets
│   ├── css/
│   │   └── style.css          Global stylesheet (black + orange theme)
│   ├── home.html              Page 1: Home / landing page
│   ├── login.html             Page 2: Login and sign-up (role-based)
│   ├── search.html            Page 3: Car search with filters
│   ├── booking.html           Page 4: Booking, license upload, payment
│   ├── review.html            Page 5: Reviews and ratings
│   ├── admin.html             Page 6: Admin and owner dashboards
│   └── help.html              Page 7: Help / FAQ / contact
│
├── backend/
│   ├── main.cpp               Entry point - starts HTTP server on port 8080
│   ├── server.h / server.cpp  POSIX socket HTTP/1.1 server with routing
│   ├── router.h               Route table - maps API paths to handlers
│   ├── algorithms.h / .cpp    All algorithm implementations (see below)
│   ├── auth.cpp               Login and registration handlers
│   ├── cars.cpp               Car listing CRUD handlers
│   ├── bookings.cpp           Booking creation and retrieval
│   ├── reviews.cpp            Review submission and retrieval
│   ├── admin.cpp              Admin stats, owner approval, user management
│   ├── utils.h                JSON helpers, file I/O, string utilities
│   └── Makefile               Build system
│
└── data/                      Pipe-delimited flat-file storage
    ├── users.dat              All user accounts (renters, owners, admins)
    ├── cars.dat               All car listings
    ├── bookings.dat           All bookings
    ├── reviews.dat            All reviews and ratings
    └── support_messages.dat   Help desk / support messages
```

---

## Pages

### Page 1 - home.html (Home / Landing Page)
- Business introduction with stats (cars listed, trips, rating)
- How it works (4-step process)
- Feature highlights (Dijkstra, greedy scheduling, verified owners)
- Links to login / sign-up before any other page is accessible
- Footer with links to help, terms, privacy

### Page 2 - login.html (Login / Sign-up)
- Role selector: Renter, Car Owner, Admin (left sidebar)
- Login tab with email and password
- Sign-up tab with full name, phone, email, password
- Car Owner sign-up additionally collects government ID type and number
- On success: redirects to search.html (renter) or admin.html (owner/admin)

### Page 3 - search.html (Vehicle Search)
- Live search bar (filters as you type)
- Left filter panel: distance slider, price slider, condition chips, fuel type, transmission
- Sort dropdown: distance (Dijkstra), price asc/desc, rating, year
- Vehicle detection: upload a car photo to auto-identify make and model
- Car grid cards with model, owner, distance, condition badge, price
- Dijkstra distance displayed in the algo status bar

### Page 4 - booking.html (Booking Page)
- Car preview at top with model, owner, price
- Date pickers (pickup and return) with auto day-count
- Pickup address input
- Driving license upload (front and back, mandatory)
- License number input
- Renter details (name, phone, email)
- Payment summary (rental cost + 5% service fee + INR 2,000 deposit)
- Greedy scheduling slot conflict check before confirming
- Full payment required upfront; deposit refunded after return

### Page 5 - review.html (Reviews and Ratings)
- Average rating display with star bar breakdown (5-star to 1-star)
- Write review form: star selector, text area, reviewer name
- Existing reviews list with avatar, name, date, stars, text
- Only verified renters who completed a trip can review

### Page 6 - admin.html (Admin + Owner Dashboard)
- Shared page with sidebar navigation; content shown based on role

Admin-specific panels:
  - Dashboard: stats cards (users, cars, bookings, pending approvals), recent activity
  - Owner approvals: table with name, email, govt ID type, ID number, status; Verify/Reject buttons
  - Car listings: all listed cars with status and remove action
  - All bookings: every booking across the platform
  - Users: all registered users with suspend action

Owner-specific panels:
  - My cars: cars listed by this owner with edit/remove
  - Add a car: form to submit a new car (model, year, fuel, transmission, condition, price, registration, location, description); goes to admin for approval
  - Booking requests: incoming rental requests with renter details, license number, accept/reject

### Page 7 - help.html (Help Page)
- Hero section with search bar to filter FAQs
- Left navigation to jump to sections
- FAQ sections: For Renters, For Car Owners, Payment and Refunds, Booking and Returns, How Algorithms Work
- FAQ accordion (click to expand/collapse)
- Right sidebar: contact info (phone, email, hours) + contact form
- Explains Dijkstra, greedy scheduling, and vehicle detection in plain language

---

## Algorithms

All algorithms are implemented in backend/algorithms.cpp.

### 1. Dijkstra's Shortest Path (O((V+E) log V))
File: algorithms.cpp - dijkstra(), nearestCars()
- A 16-node road graph of key Dehradun locations is built in memory
- User's GPS coordinates are mapped to the nearest graph node
- Dijkstra runs from that node to compute shortest road distances to all car owner nodes
- Results are used to sort cars by real road distance, not straight-line distance
- Road distance = haversine distance x 1.3 road factor

### 2. Greedy Interval Scheduling (O(n log n))
File: algorithms.cpp - greedySchedule(), isSlotAvailable()
- All existing bookings for a car are loaded as intervals [start_date, end_date]
- Before confirming a new booking, isSlotAvailable() checks for any overlap
- greedySchedule() sorts all slots by end date and selects the maximum non-overlapping set
- This prevents double bookings and optimises car utilisation

### 3. Merge Sort (O(n log n))
File: algorithms.cpp - mergeSort()
- Used to sort car listings by price, rating, distance, or year
- Standard recursive merge sort with a configurable key and ascending/descending flag
- Called from cars.cpp before returning car lists to the frontend

### 4. Binary Search (O(log n))
File: algorithms.cpp - binarySearchCar()
- Searches a sorted car list by model name prefix
- Used for fast model-name lookup when a specific car is requested
- Falls back gracefully if the list is unsorted

### 5. Vehicle Detection (Pattern Matching)
File: algorithms.cpp - detectVehicleModel()
- Accepts an image filename or path
- Matches keywords (swift, city, i20, creta, innova, nexon, xuv, polo, verna) against the filename
- Returns the matched full car model name
- In production: replace with OpenCV feature matching or a CNN image classifier

---

## Data Files (pipe-delimited flat files)

### data/users.dat
Columns: id | first_name | last_name | email | phone | password_hash | role | govt_id_type | govt_id_num | status | joined_date
- role: renter, owner, admin
- status: active, pending_verification, suspended

### data/cars.dat
Columns: id | model | owner_id | owner_name | year | fuel | transmission | condition | price | location | lat | lon | status | description | registration
- status: active, pending, removed

### data/bookings.dat
Columns: id | car_id | car_model | renter_name | renter_email | renter_phone | license_number | pickup_date | return_date | pickup_address | rental_cost | service_fee | deposit | total | status | booked_date
- status: confirmed, completed, cancelled

### data/reviews.dat
Columns: id | car_id | reviewer_name | rating | review_text | date
- rating: 1 to 5 integer

### data/support_messages.dat
Columns: id | email | subject | message | status | date
- status: open, resolved

---

## API Endpoints

Method | Path                      | Description
-------|---------------------------|------------------------------------------
POST   | /api/login                | Authenticate user (email, password, role)
POST   | /api/register             | Create new user account
GET    | /api/cars                 | List all cars (optional: ?sort=price_asc)
GET    | /api/cars/:id             | Get single car by ID
POST   | /api/owner/cars           | Add new car listing (owner)
GET    | /api/owner/cars           | Get owner's cars
POST   | /api/detect-vehicle       | Detect car model from image
POST   | /api/bookings             | Create a new booking
GET    | /api/bookings             | Get bookings for current user
GET    | /api/admin/bookings       | Get all bookings (admin)
GET    | /api/owner/bookings       | Get bookings for owner's cars
GET    | /api/reviews?car_id=X     | Get reviews for a car
POST   | /api/reviews              | Submit a review
GET    | /api/admin/stats          | Dashboard statistics (admin)
GET    | /api/admin/owners         | List all car owners (admin)
PATCH  | /api/admin/owners/:id     | Update owner verification status
GET    | /api/admin/users          | List all users (admin)
POST   | /api/support              | Submit a support message

---

## Implementation Steps

### Step 1: Prerequisites
Install a C++ compiler and tools:
```
Ubuntu/Debian:  sudo apt install g++ make
Fedora/RHEL:    sudo dnf install gcc-c++ make
macOS:          xcode-select --install
Windows:        Install MinGW-w64 or use WSL2
```

### Step 2: Get the project files
Copy the entire WheelsOnHire folder to your machine.
The directory structure must be preserved exactly as shown above.

### Step 3: Build the backend
```
cd WheelsOnHire/backend
make
```
This compiles all .cpp files and produces the wheelsonhire binary.

### Step 4: Run the backend server
```
./wheelsonhire
```
The server starts on http://localhost:8080
You will see:
  [Server] Listening on http://localhost:8080

### Step 5: Open the frontend
Open frontend/home.html in any modern browser.
All pages use relative paths so no web server is needed for the frontend.
The frontend makes API calls to http://localhost:8080.

### Step 6: Test default accounts
The following accounts are pre-loaded in data/users.dat:
- Admin:  admin@wheelsonhire.in  password: test123  role: admin
- Owner:  rajesh@email.com       password: test123  role: owner
- Renter: aman@email.com         password: test123  role: renter

Note: The default password hash in users.dat corresponds to "test123".
To change it, update the hash generated by hashPassword() in utils.h.

### Step 7: Demo mode (no backend)
All frontend pages include fallback demo data. If the backend is not running,
pages load with sample cars, bookings, and reviews from JavaScript arrays.
This lets you preview the UI without compiling the C++ backend.

---

## Notes for Production

1. Replace hashPassword() in utils.h with bcrypt or Argon2
2. Add JWT-based session tokens instead of localStorage
3. Use a proper SQL database (PostgreSQL, SQLite) instead of .dat files
4. Replace vehicle detection with OpenCV or a trained CNN model
5. Add HTTPS using Let's Encrypt or a reverse proxy (nginx)
6. Implement actual payment gateway integration (Razorpay, PayU)
7. Replace the Dehradun road graph with OpenStreetMap data via OSRM

---

WheelsOnHire - Design and Analysis of Algorithms Project
Dehradun, Uttarakhand, India - 2026
