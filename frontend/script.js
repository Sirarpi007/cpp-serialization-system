document.addEventListener("DOMContentLoaded", () => {

    const navigationItems = document.querySelectorAll(".nav-item");
    const pages = document.querySelectorAll(".page");

    const pageTitles = {
        dashboard: "Dashboard",
        products: "Products",
        customers: "Customers",
        orders: "Orders",
        serialization: "Serialization Center"
    };

    navigationItems.forEach(item => {
        item.addEventListener("click", event => {
            event.preventDefault();

            const pageName = item.dataset.page;
            if (!pageName) return;

            navigationItems.forEach(nav => nav.classList.remove("active"));
            item.classList.add("active");

            pages.forEach(page => page.classList.remove("active-page"));
            const selectedPage = document.getElementById(pageName);
            if (selectedPage) {
                selectedPage.classList.add("active-page");
            }

            const title = pageTitles[pageName] || pageName;
            document.getElementById("page-title").textContent = title;
            document.getElementById("current-section").textContent = title;
        });
    });

    function parsePhpLines(rawText) {
        if (!rawText || !rawText.trim()) return [];
        return rawText
            .split(/\r?\n/)
            .filter(line => line.trim().length > 0)
            .map(line => {
                const params = new URLSearchParams(line);
                const obj = {};
                for (const [k, v] of params.entries()) {
                    obj[k] = v;
                }
                return obj;
            });
    }

    function parsePhpResponse(rawText) {
        const params = new URLSearchParams(rawText || "");
        const result = {};
        for (const [k, v] of params.entries()) {
            result[k] = v;
        }
        return result;
    }

    async function loadStats() {
        try {
            const response = await fetch("/api/stats", {
                headers: { "Accept": "application/x-www-form-urlencoded" }
            });
            if (!response.ok) return;

            const stats = parsePhpResponse(await response.text());
            const totalProducts = document.getElementById("total-products");
            const totalCustomers = document.getElementById("total-customers");
            const totalOrders = document.getElementById("total-orders");
            const inventoryValue = document.getElementById("inventory-value");

            if (totalProducts) totalProducts.textContent = stats.products || "0";
            if (totalCustomers) totalCustomers.textContent = stats.customers || "0";
            if (totalOrders) totalOrders.textContent = stats.orders || "0";
            if (inventoryValue) inventoryValue.textContent = `$${stats.value || "0.00"}`;
        } catch (error) {
            console.error("Stats loading error:", error);
        }
    }

    async function loadProducts() {
        try {
            const response = await fetch("/api/products", {
                headers: { "Accept": "application/x-www-form-urlencoded" }
            });
            if (!response.ok) throw new Error("Failed to load products");

            const products = parsePhpLines(await response.text()).map(p => ({
                id: Number(p.id),
                name: p.name || "",
                type: p.type || "",
                price: Number(p.price),
                quantity: Number(p.quantity)
            }));

            const tableBody = document.getElementById("products-table-body");
            const searchInput = document.getElementById("product-search");
            const filterSelect = document.getElementById("product-filter");

            if (!tableBody) return products;
            tableBody.innerHTML = "";

            const searchTerm = searchInput ? searchInput.value.toLowerCase().trim() : "";
            const selectedType = filterSelect ? filterSelect.value : "All";

            const filteredProducts = products.filter(product => {
                const matchesName = product.name.toLowerCase().includes(searchTerm);
                const matchesType = selectedType === "All" || product.type === selectedType;
                return matchesName && matchesType;
            });

            filteredProducts.forEach(product => {
                const row = document.createElement("tr");

                [product.id, product.name, product.type, product.price, product.quantity].forEach(value => {
                    const cell = document.createElement("td");
                    cell.textContent = value;
                    row.appendChild(cell);
                });

                const actionCell = document.createElement("td");

                const editButton = document.createElement("button");
                editButton.textContent = "Edit";
                editButton.className = "edit-btn";
                editButton.addEventListener("click", () => {
                    const newName = prompt("Enter new product name:", product.name);
                    if (newName === null || newName.trim() === "") return;

                    const newPrice = prompt("Enter new price:", product.price);
                    if (newPrice === null || Number(newPrice) <= 0) return;

                    const newQuantity = prompt("Enter new quantity:", product.quantity);
                    if (newQuantity === null || Number(newQuantity) < 0) return;

                    updateProduct(product, newName.trim(), Number(newPrice), Number(newQuantity));
                });

                const deleteButton = document.createElement("button");
                deleteButton.textContent = "Delete";
                deleteButton.className = "delete-btn";
                deleteButton.addEventListener("click", async () => {
                    if (!confirm("Are you sure you want to delete this product?")) return;

                    try {
                        const response = await fetch(`/api/products/${product.id}`, { method: "DELETE" });
                        const result = parsePhpResponse(await response.text());
                        if (result.error) throw new Error(result.error);

                        await loadProducts();
                        await loadStats();
                    } catch (error) {
                        alert("Delete error: " + error.message);
                    }
                });

                actionCell.appendChild(editButton);
                actionCell.appendChild(deleteButton);
                row.appendChild(actionCell);
                tableBody.appendChild(row);
            });

            return products;
        } catch (error) {
            console.error("Product loading error:", error);
            return [];
        }
    }

    async function updateProduct(product, name, price, quantity) {
        try {
            const formData = new URLSearchParams();
            formData.set("name", name);
            formData.set("price", String(price));
            formData.set("quantity", String(quantity));

            const response = await fetch(`/api/products/${product.id}`, {
                method: "PUT",
                headers: { "Content-Type": "application/x-www-form-urlencoded" },
                body: formData.toString()
            });

            const result = parsePhpResponse(await response.text());
            if (result.error) throw new Error(result.error);

            await loadProducts();
            await loadStats();
            alert("Product updated successfully!");
        } catch (error) {
            alert("Update error: " + error.message);
        }
    }

    let editingCustomerId = null;

    async function loadCustomers() {
        try {
            const response = await fetch("/api/customers", {
                headers: { "Accept": "application/x-www-form-urlencoded" }
            });
            if (!response.ok) throw new Error("Failed to load customers");

            const customers = parsePhpLines(await response.text()).map(c => ({
                id: Number(c.id),
                name: c.name || "",
                email: c.email || "",
                phone: c.phone || ""
            }));

            const tableBody = document.getElementById("customers-table-body");
            const searchInput = document.getElementById("customer-search");
            if (!tableBody) return;

            tableBody.innerHTML = "";
            const searchTerm = searchInput ? searchInput.value.toLowerCase().trim() : "";

            customers
                .filter(c => c.name.toLowerCase().includes(searchTerm) || c.email.toLowerCase().includes(searchTerm))
                .forEach(customer => {
                    const row = document.createElement("tr");

                    [customer.id, customer.name, customer.email, customer.phone].forEach(value => {
                        const cell = document.createElement("td");
                        cell.textContent = value;
                        row.appendChild(cell);
                    });

                    const actionCell = document.createElement("td");

                    const editBtn = document.createElement("button");
                    editBtn.textContent = "Edit";
                    editBtn.className = "edit-btn";
                    editBtn.addEventListener("click", () => {
                        editingCustomerId = customer.id;
                        document.getElementById("customer-form-title").textContent = "Edit Customer";
                        document.getElementById("customer-id").value = customer.id;
                        document.getElementById("customer-id").disabled = true;
                        document.getElementById("customer-name").value = customer.name;
                        document.getElementById("customer-email").value = customer.email;
                        document.getElementById("customer-phone").value = customer.phone;
                        document.getElementById("customer-submit-btn").textContent = "Update Customer";
                        document.getElementById("customer-cancel-btn").style.display = "inline-block";
                    });

                    const deleteBtn = document.createElement("button");
                    deleteBtn.textContent = "Delete";
                    deleteBtn.className = "delete-btn";
                    deleteBtn.addEventListener("click", async () => {
                        if (!confirm("Are you sure you want to delete this customer?")) return;

                        try {
                            const response = await fetch(`/api/customers/${customer.id}`, { method: "DELETE" });
                            const result = parsePhpResponse(await response.text());
                            if (result.error) throw new Error(result.error);

                            await loadCustomers();
                            await loadStats();
                        } catch (error) {
                            alert("Delete error: " + error.message);
                        }
                    });

                    actionCell.appendChild(editBtn);
                    actionCell.appendChild(deleteBtn);
                    row.appendChild(actionCell);
                    tableBody.appendChild(row);
                });
        } catch (error) {
            console.error("Customer loading error:", error);
        }
    }

    function resetCustomerForm() {
        editingCustomerId = null;
        const form = document.getElementById("customer-form");
        if (form) form.reset();
        document.getElementById("customer-form-title").textContent = "Add New Customer";
        document.getElementById("customer-id").disabled = false;
        document.getElementById("customer-submit-btn").textContent = "Add Customer";
        document.getElementById("customer-cancel-btn").style.display = "none";
    }

    const customerCancelBtn = document.getElementById("customer-cancel-btn");
    if (customerCancelBtn) {
        customerCancelBtn.addEventListener("click", resetCustomerForm);
    }

    const customerForm = document.getElementById("customer-form");
    if (customerForm) {
        customerForm.addEventListener("submit", async event => {
            event.preventDefault();

            const formData = new URLSearchParams();
            formData.set("name", document.getElementById("customer-name").value.trim());
            formData.set("email", document.getElementById("customer-email").value.trim());
            formData.set("phone", document.getElementById("customer-phone").value.trim());

            const message = document.getElementById("customer-message");

            try {
                let response;
                if (editingCustomerId !== null) {
                    response = await fetch(`/api/customers/${editingCustomerId}`, {
                        method: "PUT",
                        headers: { "Content-Type": "application/x-www-form-urlencoded" },
                        body: formData.toString()
                    });
                } else {
                    formData.set("id", String(Number(document.getElementById("customer-id").value)));
                    response = await fetch("/api/customers", {
                        method: "POST",
                        headers: { "Content-Type": "application/x-www-form-urlencoded" },
                        body: formData.toString()
                    });
                }

                const result = parsePhpResponse(await response.text());
                if (!response.ok || result.error) {
                    throw new Error(result.error || "Customer operation failed");
                }

                message.textContent = editingCustomerId !== null
                    ? "Customer updated successfully!"
                    : "Customer added successfully!";
                message.style.color = "green";

                resetCustomerForm();
                await loadCustomers();
                await loadStats();
            } catch (error) {
                message.textContent = error.message;
                message.style.color = "red";
            }
        });
    }

    async function loadOrders() {
        try {
            const response = await fetch("/api/orders", {
                headers: { "Accept": "application/x-www-form-urlencoded" }
            });
            if (!response.ok) throw new Error("Failed to load orders");

            const orders = parsePhpLines(await response.text()).map(o => ({
                id: Number(o.id),
                customerId: Number(o.customerId),
                status: o.status || "Pending",
                itemsCount: Number(o.itemsCount),
                total: Number(o.total)
            }));

            const tableBody = document.getElementById("orders-table-body");
            if (!tableBody) return;
            tableBody.innerHTML = "";

            orders.forEach(order => {
                const row = document.createElement("tr");
                [order.id, order.customerId, order.status, order.itemsCount, `$${order.total.toFixed(2)}`].forEach(val => {
                    const cell = document.createElement("td");
                    cell.textContent = val;
                    row.appendChild(cell);
                });

                const actionCell = document.createElement("td");
                const deleteBtn = document.createElement("button");
                deleteBtn.textContent = "Delete";
                deleteBtn.className = "delete-btn";
                deleteBtn.addEventListener("click", async () => {
                    if (!confirm("Delete this order?")) return;
                    try {
                        const res = await fetch(`/api/orders/${order.id}`, { method: "DELETE" });
                        const result = parsePhpResponse(await res.text());
                        if (result.error) throw new Error(result.error);

                        await loadOrders();
                        await loadStats();
                    } catch (error) {
                        alert("Delete error: " + error.message);
                    }
                });

                actionCell.appendChild(deleteBtn);
                row.appendChild(actionCell);
                tableBody.appendChild(row);
            });
        } catch (error) {
            console.error("Orders loading error:", error);
        }
    }

    const orderForm = document.getElementById("order-form");
    if (orderForm) {
        orderForm.addEventListener("submit", async event => {
            event.preventDefault();

            const formData = new URLSearchParams();
            formData.set("id", String(Number(document.getElementById("order-id").value)));
            formData.set("customerId", String(Number(document.getElementById("order-customer-id").value)));
            formData.set("productId", String(Number(document.getElementById("order-product-id").value)));
            formData.set("quantity", String(Number(document.getElementById("order-quantity").value)));

            const message = document.getElementById("order-message");

            try {
                const response = await fetch("/api/orders", {
                    method: "POST",
                    headers: { "Content-Type": "application/x-www-form-urlencoded" },
                    body: formData.toString()
                });

                const result = parsePhpResponse(await response.text());
                if (!response.ok || result.error) {
                    throw new Error(result.error || "Order could not be created");
                }

                message.textContent = "Order created successfully!";
                message.style.color = "green";

                orderForm.reset();
                await loadOrders();
                await loadProducts();
                await loadStats();
            } catch (error) {
                message.textContent = error.message;
                message.style.color = "red";
            }
        });
    }

    const productSearch = document.getElementById("product-search");
    const productFilter = document.getElementById("product-filter");
    if (productSearch) productSearch.addEventListener("input", loadProducts);
    if (productFilter) productFilter.addEventListener("change", loadProducts);

    const customerSearch = document.getElementById("customer-search");
    if (customerSearch) customerSearch.addEventListener("input", loadCustomers);

    const dateElement = document.getElementById("today-date");
    if (dateElement) {
        dateElement.textContent = new Intl.DateTimeFormat("en-US", {
            weekday: "long",
            year: "numeric",
            month: "long",
            day: "numeric"
        }).format(new Date());
    }

    const productType = document.getElementById("product-type");
    const physicalField = document.getElementById("physical-field");
    const digitalField = document.getElementById("digital-field");

    if (productType) {
        productType.addEventListener("change", () => {
            if (productType.value === "Physical") {
                physicalField.style.display = "block";
                digitalField.style.display = "none";
            } else {
                physicalField.style.display = "none";
                digitalField.style.display = "block";
            }
        });
    }

    const productForm = document.getElementById("product-form");
    if (productForm) {
        productForm.addEventListener("submit", async event => {
            event.preventDefault();

            const type = document.getElementById("product-type").value;
            const formData = new URLSearchParams();
            formData.set("id", String(Number(document.getElementById("product-id").value)));
            formData.set("name", document.getElementById("product-name").value.trim());
            formData.set("type", type);
            formData.set("price", String(Number(document.getElementById("product-price").value)));
            formData.set("quantity", String(Number(document.getElementById("product-quantity").value)));

            if (type === "Physical") {
                formData.set("weight", String(Number(document.getElementById("product-weight").value)));
            } else {
                formData.set("fileSize", String(Number(document.getElementById("product-size").value)));
            }

            const message = document.getElementById("product-message");

            try {
                const response = await fetch("/api/products", {
                    method: "POST",
                    headers: { "Content-Type": "application/x-www-form-urlencoded" },
                    body: formData.toString()
                });

                const result = parsePhpResponse(await response.text());
                if (!response.ok || result.error) {
                    throw new Error(result.error || "Product could not be added");
                }

                message.textContent = "Product added successfully!";
                message.style.color = "green";

                productForm.reset();
                document.getElementById("physical-field").style.display = "block";
                document.getElementById("digital-field").style.display = "none";

                await loadProducts();
                await loadStats();
            } catch (error) {
                message.textContent = error.message;
                message.style.color = "red";
            }
        });
    }

    const serializationMessage = document.getElementById("serialization-message");

    async function runSerializationAction(endpoint, successText, reloadAfter = false) {
        try {
            const response = await fetch(endpoint, {
                method: "POST",
                headers: { "Content-Type": "application/x-www-form-urlencoded" },
                body: "action=run"
            });

            const result = parsePhpResponse(await response.text());
            if (!response.ok || result.status === "error" || result.error) {
                throw new Error(result.error || "Serialization action failed");
            }

            if (serializationMessage) {
                serializationMessage.textContent = successText;
                serializationMessage.style.color = "green";
            }

            if (reloadAfter) {
                await loadOrders();
                await loadProducts();
                await loadCustomers();
                await loadStats();
            }
        } catch (error) {
            if (serializationMessage) {
                serializationMessage.textContent = error.message;
                serializationMessage.style.color = "red";
            }
        }
    }

    const saveTxtBtn = document.getElementById("save-txt-btn");
    const loadTxtBtn = document.getElementById("load-txt-btn");
    const saveBinBtn = document.getElementById("save-bin-btn");
    const loadBinBtn = document.getElementById("load-bin-btn");

    if (saveTxtBtn) saveTxtBtn.addEventListener("click", () => runSerializationAction("/api/serialization/save-txt", "Saved to inventory_data.txt"));
    if (loadTxtBtn) loadTxtBtn.addEventListener("click", () => runSerializationAction("/api/serialization/load-txt", "Loaded from inventory_data.txt", true));
    if (saveBinBtn) saveBinBtn.addEventListener("click", () => runSerializationAction("/api/serialization/save-bin", "Saved to inventory_data.bin"));
    if (loadBinBtn) loadBinBtn.addEventListener("click", () => runSerializationAction("/api/serialization/load-bin", "Loaded from inventory_data.bin", true));

    loadProducts();
    loadCustomers();
    loadOrders();
    loadStats();

});